#include "sd_logger.h"
#include "config.h"
#include "record.h"
#include <SPI.h>
#include <SD.h>
#include <time.h>

static String todayFile(bool timeValid) {
  if (!timeValid) return "/ast_nodate.csv";
  time_t now = time(nullptr);
  struct tm t;
  gmtime_r(&now, &t);
  char buf[24];
  strftime(buf, sizeof(buf), "/ast_%Y%m%d.csv", &t);
  return String(buf);
}

bool SdLogger::begin() {
  _ok = SD.begin(PIN_SD_CS);
  if (_ok) prune();
  return _ok;
}

bool SdLogger::append(const String &line, bool timeValid) {
  if (!_ok) return false;
  String path = todayFile(timeValid);
  bool isNew = !SD.exists(path);
  File f = SD.open(path, FILE_APPEND);
  if (!f) { _ok = false; return false; }              // card removed or full: try begin() again later
  if (isNew) f.println(RECORD_HEADER);
  f.println(line);
  f.close();                                          // closing after every record keeps the file safe on power loss
  if (path != _lastDay) { _lastDay = path; prune(); } // new day: remove files older than 7 days
  return true;
}

void SdLogger::flush() {
  // Files are closed after every write, so there is nothing buffered. Kept so the main code reads clearly.
}

void SdLogger::prune() {
  const int MAX_FILES = 40;
  String names[MAX_FILES];
  int n = 0;
  File root = SD.open("/");
  if (!root) return;
  for (File f = root.openNextFile(); f && n < MAX_FILES; f = root.openNextFile()) {
    String name = String(f.name());
    if (name.startsWith("/")) name = name.substring(1);
    if (name.startsWith("ast_2")) names[n++] = name;  // dated log files: ast_YYYYMMDD.csv
    f.close();
  }
  root.close();
  // Sort by name (= by date), oldest first.
  for (int i = 0; i < n - 1; i++)
    for (int j = i + 1; j < n; j++)
      if (names[j] < names[i]) { String t = names[i]; names[i] = names[j]; names[j] = t; }
  for (int i = 0; i < n - SD_KEEP_DAYS; i++) SD.remove("/" + names[i]);
}
