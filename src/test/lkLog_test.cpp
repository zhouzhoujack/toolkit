#include <gtest/gtest.h>

#include "lkGLog.h"

#include <cstdlib>
#include <regex>
#include <string>

//  LOGI / LOGW / LOGE / LOGF write to the tl log channels and prefix each message
//  with "[HH:MM:SS.mmm file:line]" (macros are defined in lkGLog.h).

TEST (LogMacros, LogiGoesToTheInfoChannel)
{
  //  LOGI is backed by the info channel, so it is visible even at verbosity 0.
  toolkit::logkit::set_verbosity (0);

  testing::internal::CaptureStdout ();
  LOGI << "info message";
  std::string out = testing::internal::GetCapturedStdout ();

  EXPECT_NE (out.find ("[info]["), std::string::npos);
  EXPECT_NE (out.find ("] info message"), std::string::npos);
}

TEST (LogMacros, LogdIsHiddenByDefaultAndEnabledAtVeryVerboseLevel)
{
  int original_verbosity = toolkit::logkit::get_verbosity ();

  toolkit::logkit::set_verbosity (10);
  testing::internal::CaptureStdout ();
  LOGD << "debug message";
  std::string out = testing::internal::GetCapturedStdout ();
  EXPECT_TRUE (out.empty ()) << out;

  toolkit::logkit::set_verbosity (100);
  testing::internal::CaptureStdout ();
  LOGD << "debug message";
  out = testing::internal::GetCapturedStdout ();
  EXPECT_NE (out.find ("[debug]["), std::string::npos);
  EXPECT_NE (out.find ("] debug message"), std::string::npos);

  toolkit::logkit::set_verbosity (original_verbosity);
}

TEST (LogMacros, MessageIsPrefixedWithTimeAndLocation)
{
  testing::internal::CaptureStdout ();
  LOGW << "located message";
  std::string out = testing::internal::GetCapturedStdout ();

  //  [warn][21:41:08.261 lkLog_test.cpp:42] located message
  EXPECT_NE (out.find ("[warn]["), std::string::npos);
  EXPECT_NE (out.find (" lkLog_test.cpp:"), std::string::npos);
  EXPECT_NE (out.find ("] located message"), std::string::npos);
  EXPECT_TRUE (std::regex_search (out, std::regex ("\\[warn\\]\\[\\d\\d:\\d\\d:\\d\\d\\.\\d\\d\\d [^\\]]*lkLog_test\\.cpp:\\d+\\] ")))
      << out;
}

TEST (LogMacros, LogwAndLogeGoToTheirChannels)
{
  testing::internal::CaptureStdout ();
  LOGW << "warn text";
  std::string out = testing::internal::GetCapturedStdout ();
  EXPECT_NE (out.find ("[warn]["), std::string::npos);
  EXPECT_NE (out.find ("warn text"), std::string::npos);

  testing::internal::CaptureStderr ();
  LOGE << "error text";
  std::string err = testing::internal::GetCapturedStderr ();
  EXPECT_NE (err.find ("[error]["), std::string::npos);
  EXPECT_NE (err.find ("error text"), std::string::npos);
}

TEST (LogMacros, LogfPrintsThenAborts)
{
  //  LOGF flushes the message and terminates the process.
  EXPECT_DEATH (LOGF << "fatal " << 42, "\\[fatal\\].*fatal 42");
}

// ---------------------------------------------------------------------------
//  Custom types: values are converted with toolkit::logkit::to_string (t).
//  1) a to_string() member is used by the default implementation
//  2) for types that cannot be changed, to_string can be specialised
// ---------------------------------------------------------------------------

namespace test_types
{

struct Celsius
{
  double value;
  std::string to_string () const
  {
    return toolkit::logkit::to_string (value) + "C";
  }
};

struct Point
{
  int x, y;
};

} // namespace test_types

namespace toolkit { namespace logkit
{

template <>
std::string to_string (const test_types::Point &p)
{
  return "(" + to_string (p.x) + "," + to_string (p.y) + ")";
}

} }

TEST (LogMacros, CustomTypeWithToStringMember)
{
  testing::internal::CaptureStdout ();
  LOGI << "temp " << test_types::Celsius { 21.5 };
  std::string out = testing::internal::GetCapturedStdout ();
  EXPECT_NE (out.find ("temp 21.5C"), std::string::npos) << out;
}

TEST (LogMacros, CustomTypeWithToStringSpecialisation)
{
  testing::internal::CaptureStdout ();
  LOGI << "point " << test_types::Point { 3, 4 };
  std::string out = testing::internal::GetCapturedStdout ();
  EXPECT_NE (out.find ("point (3,4)"), std::string::npos) << out;
}

TEST (LogMacros, ProgramNameIsShownAfterLevelTag)
{
  EXPECT_EQ (toolkit::logkit::get_program_name (), "");

  toolkit::logkit::set_program_name ("myprog");
  EXPECT_EQ (toolkit::logkit::get_program_name (), "myprog");

  testing::internal::CaptureStdout ();
  LOGI << "with program";
  std::string out = testing::internal::GetCapturedStdout ();

  //  [info][myprog][21:41:08.261 lkLog_test.cpp:42] with program
  EXPECT_NE (out.find ("[info][myprog]["), std::string::npos) << out;

  toolkit::logkit::set_program_name ("");
  testing::internal::CaptureStdout ();
  LOGI << "without program";
  out = testing::internal::GetCapturedStdout ();
  EXPECT_EQ (out.find ("[myprog]"), std::string::npos) << out;
}

TEST (LogMacros, LogsCanBeDisabledGlobally)
{
  EXPECT_TRUE (toolkit::logkit::get_logs_enabled ());

  toolkit::logkit::set_logs_enabled (false);
  EXPECT_FALSE (toolkit::logkit::get_logs_enabled ());

  testing::internal::CaptureStdout ();
  LOGI << "hidden info";
  LOGW << "hidden warn";
  std::string out = testing::internal::GetCapturedStdout ();
  EXPECT_TRUE (out.empty ()) << out;

  testing::internal::CaptureStderr ();
  LOGE << "hidden error";
  std::string err = testing::internal::GetCapturedStderr ();
  EXPECT_TRUE (err.empty ()) << err;

  toolkit::logkit::set_logs_enabled (true);
  testing::internal::CaptureStdout ();
  LOGI << "visible again";
  out = testing::internal::GetCapturedStdout ();
  EXPECT_NE (out.find ("visible again"), std::string::npos) << out;
}

TEST (LogMacros, ProgramSpecificEnvOverridesGlobalSetting)
{
  //  "my-test-tool" maps to LOGKIT_ENABLE_LOGS_MY_TEST_TOOL
  setenv ("LOGKIT_ENABLE_LOGS", "0", 1);
  setenv ("LOGKIT_ENABLE_LOGS_MY_TEST_TOOL", "1", 1);

  toolkit::logkit::set_program_name ("my-test-tool");
  EXPECT_TRUE (toolkit::logkit::get_logs_enabled ());

  setenv ("LOGKIT_ENABLE_LOGS_MY_TEST_TOOL", "0", 1);
  toolkit::logkit::set_program_name ("my-test-tool");
  EXPECT_FALSE (toolkit::logkit::get_logs_enabled ());

  //  without a program specific setting the global one applies again
  unsetenv ("LOGKIT_ENABLE_LOGS_MY_TEST_TOOL");
  setenv ("LOGKIT_ENABLE_LOGS", "1", 1);
  toolkit::logkit::set_program_name ("my-test-tool");
  EXPECT_TRUE (toolkit::logkit::get_logs_enabled ());

  unsetenv ("LOGKIT_ENABLE_LOGS");
  toolkit::logkit::set_program_name ("");
  toolkit::logkit::set_logs_enabled (true);
}
