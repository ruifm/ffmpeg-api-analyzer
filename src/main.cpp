#include "clang/ASTMatchers/ASTMatchFinder.h"
#include "clang/ASTMatchers/ASTMatchers.h"
#include "clang/Tooling/CompilationDatabase.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/JSON.h"
#include "llvm/Support/raw_ostream.h"

#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>

static llvm::cl::OptionCategory ToolCategory("ffmpeg-api-analyzer");

static llvm::cl::opt<std::string> BuildPath("p", llvm::cl::desc("Build path"),
                                            llvm::cl::Optional,
                                            llvm::cl::cat(ToolCategory));

static llvm::cl::list<std::string>
    SourcePaths(llvm::cl::Positional, llvm::cl::desc("[<source0> ...]"),
                llvm::cl::ZeroOrMore, llvm::cl::cat(ToolCategory));

static constexpr std::array<llvm::StringLiteral, 7> FFmpegLibDirs = {
    "libavcodec",  "libavformat", "libavutil",    "libavdevice",
    "libavfilter", "libswscale",  "libswresample"};

static constexpr std::array<llvm::StringLiteral, 8> FFmpegPrefixes = {
    "av_",       "avcodec_",  "avformat_", "avio_",
    "avfilter_", "avdevice_", "sws_",      "swr_"};

static bool isFFmpegHeader(llvm::StringRef path) {
  return llvm::any_of(FFmpegLibDirs, [&](llvm::StringRef dir) {
    std::string pattern = ("/" + dir + "/").str();
    return path.contains(pattern);
  });
}

static bool hasFFmpegPrefix(llvm::StringRef name) {
  return llvm::any_of(FFmpegPrefixes, [&](llvm::StringRef prefix) {
    return name.starts_with(prefix);
  });
}

static bool isFFmpegFunction(const clang::FunctionDecl *fd,
                             const clang::SourceManager &sm) {
  // Check header path first (more reliable)
  clang::SourceLocation declLoc = fd->getLocation();
  if (declLoc.isValid()) {
    llvm::StringRef declFile = sm.getFilename(sm.getSpellingLoc(declLoc));
    if (isFFmpegHeader(declFile)) {
      return true;
    }
  }
  return hasFFmpegPrefix(fd->getName()); // fall back to name prefix
}

// file -> enclosing function -> list of FFmpeg APIs called
using ResultsMap =
    std::map<std::string, std::map<std::string, std::vector<std::string>>>;

class FFmpegCallHandler
    : public clang::ast_matchers::MatchFinder::MatchCallback {
public:
  explicit FFmpegCallHandler(ResultsMap &r) : results(r) {}

  void
  run(const clang::ast_matchers::MatchFinder::MatchResult &match) override {
    const auto *call = match.Nodes.getNodeAs<clang::CallExpr>("call");
    const auto *calleeDecl =
        match.Nodes.getNodeAs<clang::FunctionDecl>("callee");
    const auto *enclosing =
        match.Nodes.getNodeAs<clang::FunctionDecl>("enclosing");

    if (call == nullptr || calleeDecl == nullptr || enclosing == nullptr) {
      return;
    }

    const clang::SourceManager &sm = *match.SourceManager;

    if (!isFFmpegFunction(calleeDecl, sm)) {
      return;
    }

    clang::SourceLocation callLoc = sm.getExpansionLoc(call->getBeginLoc());
    if (callLoc.isInvalid()) {
      return;
    }

    llvm::StringRef srcFile = sm.getFilename(callLoc);
    if (srcFile.empty()) {
      return;
    }

    std::string enclosingName = enclosing->getNameAsString();
    std::string calleeName = calleeDecl->getNameAsString();

    auto &apis = results[srcFile.str()][enclosingName];
    if (llvm::find(apis, calleeName) == apis.end()) {
      apis.push_back(calleeName);
    }
  }

private:
  ResultsMap &results;
};

static llvm::json::Value toJSON(const ResultsMap &results) {
  llvm::json::Object root;
  for (const auto &[file, functions] : results) {
    llvm::json::Object fileObj;
    for (const auto &[func, apis] : functions) {
      llvm::json::Array apiArr;
      for (const auto &api : apis) {
        apiArr.push_back(api);
      }
      fileObj[func] = std::move(apiArr);
    }
    root[file] = std::move(fileObj);
  }
  llvm::json::Array arr;
  arr.push_back(std::move(root));
  return llvm::json::Value(std::move(arr));
}

struct DriverConfig {
  std::unique_ptr<clang::tooling::CompilationDatabase> db;
  std::vector<std::string> sources;
};

static llvm::Expected<DriverConfig> parseOptions(int &argc, const char **argv) {
  // Handle -- <extra compiler flags> before LLVM parses options
  std::string errMsg;
  auto fixedDB = clang::tooling::FixedCompilationDatabase::loadFromCommandLine(
      argc, argv, errMsg);

  llvm::cl::HideUnrelatedOptions(ToolCategory);
  llvm::cl::ParseCommandLineOptions(argc, argv);

  std::unique_ptr<clang::tooling::CompilationDatabase> db;
  if (fixedDB) {
    db = std::move(fixedDB);
  } else if (!BuildPath.empty()) {
    db = clang::tooling::CompilationDatabase::loadFromDirectory(BuildPath,
                                                                errMsg);
  } else {
    db = clang::tooling::CompilationDatabase::autoDetectFromDirectory(".",
                                                                      errMsg);
  }
  if (!db) {
    return llvm::make_error<llvm::StringError>(
        "Error loading compilation database: " + errMsg,
        llvm::inconvertibleErrorCode());
  }

  std::vector<std::string> sources(SourcePaths.begin(), SourcePaths.end());
  if (sources.empty()) {
    // If no sources provided, use all files from the compilation database
    sources = db->getAllFiles();
  }

  if (sources.empty()) {
    return llvm::make_error<llvm::StringError>(
        "No source files found. Provide files or use -p <build-dir>.",
        llvm::inconvertibleErrorCode());
  }

  return DriverConfig{std::move(db), std::move(sources)};
}

static int analyze(clang::tooling::CompilationDatabase &db,
                   const std::vector<std::string> &sources,
                   ResultsMap &results) {
  clang::tooling::ClangTool tool(db, sources);

  FFmpegCallHandler handler(results);
  clang::ast_matchers::MatchFinder finder;

  using namespace clang::ast_matchers;
  finder.addMatcher(callExpr(hasAncestor(functionDecl().bind("enclosing")),
                             callee(functionDecl().bind("callee")))
                        .bind("call"),
                    &handler);

  auto actionFactory = clang::tooling::newFrontendActionFactory(&finder);
  return tool.run(actionFactory.get());
}

static void report(const ResultsMap &results, llvm::raw_ostream &os) {
  llvm::json::Value json = toJSON(results);
  os << llvm::formatv("{0:2}\n", json);
}

int main(int argc, const char **argv) {
  auto config = parseOptions(argc, argv);
  if (!config) {
    llvm::errs() << toString(config.takeError()) << "\n";
    return 1;
  }

  ResultsMap results;
  int ret = analyze(*config->db, config->sources, results);

  report(results, llvm::outs());
  return ret;
}
