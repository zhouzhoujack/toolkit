/**
 *  @brief glog-style logging macros backed by the tl log channels
 *
 *  This header used to be a thin wrapper around Google's glog. The library no
 *  longer depends on glog; LOGD/LOGI/LOGW/LOGE/LOGF now write to the tl channels and
 *  prefix every message with a timestamp and the source location.
 *
 *  Each macro expands to a small level-bound class (toolkit::logkit::LogDebug, toolkit::logkit::LogInfo,
 *  toolkit::logkit::LogWarn, toolkit::logkit::LogError, toolkit::logkit::LogFatal) which already carries its channel, so only the
 *  source location has to be passed in:
 *
 *      [info][HH:MM:SS.mmm file.cc:123] message
 *
 *      LOGI << "starting phase " << phase;   // -> toolkit::logkit::info   (stdout, always visible)
 *      LOGD << "debug state " << state;      // -> toolkit::logkit::debug  (stdout, verbosity >= 100)
 *      LOGW << "value: " << v;               // -> toolkit::logkit::warn   (stdout, "[warn]" tag)
 *      LOGE << "cannot open " << path;       // -> toolkit::logkit::error  (stderr, "[error]" tag)
 *      LOGF << "unrecoverable error";        // -> toolkit::logkit::fatal  (stderr, "[fatal]" tag, then abort ())
 *
 *  Example output:
 *      [info][12:34:56.789 foo.cc:42] starting phase 3
 *      [warn][12:34:56.790 foo.cc:43] value: 7
 *      [error][12:34:56.791 foo.cc:44] cannot open x.txt
 *      [fatal][12:34:56.792 foo.cc:45] unrecoverable error
 *
 *  LOGF is not a catchable error: it flushes the message and calls abort ().
 *  A direct "toolkit::logkit::info << ..." (without a macro) is written as "[info] message"
 *  (level tag only, no time/location).
 */

#ifndef HDR_lkGLog
#define HDR_lkGLog

#include "lkLog.h"

namespace toolkit {
namespace logkit {

/**
 *  @brief Set the verbosity level
 *
 *  Predefined levels are:
 *    0: none
 *    10: basic
 *    11: basic timing
 *    20: detailed
 *    21: detailed timing
 *    30: verbose
 *    31: verbose timing
 *    100+: very verbose
 *
 *  The initial level is 10; KLAYOUT_VERBOSITY overrides it.
 */
LK_EXPORT void set_verbosity (int level);

/**
 *  @brief Get the verbosity level
 */
LK_EXPORT int get_verbosity ();

/**
 *  @brief Set the program name shown in the log prefix
 *
 *  When set, every log line carries an extra "[name]" tag right after the
 *  level tag:
 *
 *      [info][myprog][12:34:56.789 foo.cc:42] message
 *
 *  An empty name (the default) means no tag is written.
 */
LK_EXPORT void set_program_name (const std::string &name);

/**
 *  @brief Get the program name
 */
LK_EXPORT const std::string &get_program_name ();

/**
 *  @brief Enable or disable all log output
 *
 *  When disabled every channel (debug/log/info/warn/error/fatal) drops its
 *  output: nothing is written to stdout or stderr. The setting is process
 *  global and is meant as a master switch, e.g. for silent production runs.
 *
 *  Its initial value comes from the LOGKIT_ENABLE_LOGS environment variable;
 *  "0", "off", "false" or "no" (case insensitive) disable the output, any
 *  other non-empty value enables it, and an unset variable leaves it enabled.
 *
 *  A program can override that global setting with
 *  LOGKIT_ENABLE_LOGS_<PROGNAME>, where <PROGNAME> is the program name
 *  (see set_program_name ()) upper-cased with every character other than A-Z and
 *  0-9 replaced by '_'. E.g. for program "my-app" the variable is
 *  LOGKIT_ENABLE_LOGS_MY_APP.
 */
LK_EXPORT void set_logs_enabled (bool on);

/**
 *  @brief Returns true if log output is enabled
 */
LK_EXPORT bool get_logs_enabled ();

} // namespace logkit
} // namespace toolkit

#define LOGD toolkit::logkit::LogDebug (__FILE__, __LINE__)
#define LOGI toolkit::logkit::LogInfo (__FILE__, __LINE__)
#define LOGW toolkit::logkit::LogWarn (__FILE__, __LINE__)
#define LOGE toolkit::logkit::LogError (__FILE__, __LINE__)
#define LOGF toolkit::logkit::LogFatal (__FILE__, __LINE__)

#endif
