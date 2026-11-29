// Exercise the same logging API in header-only and compiled C++17 modes.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Logger.h"

#include <cassert>
#include <sstream>

int main(){
  std::ostringstream output;
  LogInfoIf(false) << "";
  auto* supervisor = Logger::getStreamBufferSupervisorPtr();
  supervisor->setStreamBuffer(output.rdbuf());
  static_assert(Logger::LogLevel::ALERT == Logger::LogLevel::WARNING);
  Logger::setMaxLogLevel(2);
  LogAlert << "alert-alias" << std::endl;
  LogWarning << "warning-alias" << std::endl;
  LogAlertIf(false) << "hidden-alert" << std::endl;
  LogNotice << "hidden-notice" << std::endl;
  for( int i = 0 ; i < 2 ; ++i ){
    LogAlertOnce << "alert-once" << std::endl;
  }
  const auto warningLogs = output.str();
  const std::string warningPrefix = LOGGER_STR_COLOR_MAGENTA " WARN" LOGGER_STR_COLOR_RESET;
  assert(warningLogs.find(warningPrefix + ": alert-alias") != std::string::npos);
  assert(warningLogs.find(warningPrefix + ": warning-alias") != std::string::npos);
  assert(warningLogs.find("hidden-alert") == std::string::npos);
  assert(warningLogs.find("hidden-notice") == std::string::npos);
  const auto alertOnce = warningLogs.find("alert-once");
  assert(alertOnce != std::string::npos);
  assert(warningLogs.find("alert-once", alertOnce + 1) == std::string::npos);

  output.str("");
  Logger::setMaxLogLevel(Logger::LogLevel::NOTICE);
  LogWarning << "warning-marker" << std::endl;
  LogNotice("notice-marker %d", 42);
  LogNoticeIf(false) << "conditional-marker" << std::endl;
  LogInfo << "hidden-info" << std::endl;
  for( int i = 0 ; i < 2 ; ++i ){
    LogNoticeOnce << "notice-once-marker" << std::endl;
  }
  const auto noticeLogs = output.str();
  assert(noticeLogs.find(LOGGER_STR_COLOR_MAGENTA " WARN" LOGGER_STR_COLOR_RESET) != std::string::npos);
  assert(noticeLogs.find(LOGGER_STR_COLOR_YELLOW " NOTE" LOGGER_STR_COLOR_RESET) != std::string::npos);
  assert(noticeLogs.find("notice-marker 42") != std::string::npos);
  assert(noticeLogs.find("conditional-marker") == std::string::npos);
  assert(noticeLogs.find("hidden-info") == std::string::npos);
  const auto noticeOnce = noticeLogs.find("notice-once-marker");
  assert(noticeOnce != std::string::npos);
  assert(noticeLogs.find("notice-once-marker", noticeOnce + 1) == std::string::npos);

  output.str("");
  Logger::setMaxLogLevel(Logger::LogLevel::TRACE);
  Logger::setEnableColors(false);
  Logger::setPrefixFormat("");
  for( int i = 0 ; i < 3 ; ++i ){
    LogInfoOnce << "once-marker" << std::endl;
    LogInfo << "regular-marker" << std::endl;
  }
  LogInfoOnce << "other-marker" << std::endl;
  // Keep the supervisor attached to a stream buffer that outlives this capture.
  supervisor->setStreamBuffer(std::cerr.rdbuf());

  const auto logs = output.str();
  const auto once = logs.find("once-marker");
  assert(once != std::string::npos);
  assert(logs.find("once-marker", once + 1) == std::string::npos);
  assert(logs.find("other-marker") != std::string::npos);
  size_t begin{0};
  int regularCount{0};
  while( (begin = logs.find("regular-marker", begin)) != std::string::npos ){
    ++regularCount;
    ++begin;
  }
  assert(regularCount == 3);

#ifdef SIMPLE_CPP_LOGGER_COMPILED
  supervisor->setStreamBuffer(output.rdbuf());
  LoggerUtils::StreamCapture capture;
  *supervisor << "heading\nprogress 10%\rprogress 100%\r\n";
  *supervisor << "old first row\nold second row\n";
  *supervisor << '\033' << "[" << 2 << "F" << "\033[2K";
  *supervisor << "\033[32mnew first row\033[0m\nnew second row\n";
  *supervisor << "done" << std::endl;
  std::cout << "stdout\n";
  std::cerr << "stderr\n";
  assert(capture.drain(5, 4).empty());
  const std::vector<std::string> expectedBatch{"heading", "progress 100%", "new first row"};
  assert(capture.drain(5, 3) == expectedBatch);
  std::cout << "\033[2F" << "updated stdout\n\033[1E";
  const std::vector<std::string> expectedTail{"new second row", "done", "updated stdout", "stderr"};
  assert(capture.finishLines() == expectedTail);
  supervisor->setStreamBuffer(std::cerr.rdbuf());
#endif
}
