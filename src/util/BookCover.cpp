#include "BookCover.h"

#include <Epub.h>
#include <FsHelpers.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>
#include <Txt.h>
#include <Xtc.h>

bool bookThumbPath(const std::string& bookPath, const int thumbPx, std::string& out) {
  if (FsHelpers::hasReflowableBookExtension(bookPath)) {
    auto epub = makeUniqueNoThrow<Epub>(bookPath, "/.crosspoint");
    if (!epub) return false;
    out = epub->getThumbBmpPath(thumbPx);
    // The companion lookup probes many file names, so a made thumb skips it.
    return !Txt::isTxtOrMd(bookPath) || Storage.exists(out.c_str()) || !Txt::findCompanionCoverImage(bookPath).empty();
  }
  if (FsHelpers::hasXtcExtension(bookPath)) {
    auto xtc = makeUniqueNoThrow<Xtc>(bookPath, "/.crosspoint");
    if (!xtc) return false;
    out = xtc->getThumbBmpPath(thumbPx);
    return true;
  }
  return false;
}

bool generateBookThumb(const std::string& bookPath, const int thumbPx) {
  if (FsHelpers::hasReflowableBookExtension(bookPath)) {
    auto epub = makeUniqueNoThrow<Epub>(bookPath, "/.crosspoint");
    if (!epub) {
      LOG_ERR("COVER", "OOM: cover EPUB");
      return false;
    }
    if (Txt::isTxtOrMd(bookPath)) {
      const auto companionCover = Txt::findCompanionCoverImage(bookPath);
      if (companionCover.empty()) return false;
      epub->setupCacheDir();
      return Txt::convertCoverImageToBmp(companionCover, epub->getThumbBmpPath(thumbPx), thumbPx);
    }
    return epub->generateThumbBmpFromSource(thumbPx);
  }
  if (FsHelpers::hasXtcExtension(bookPath)) {
    auto xtc = makeUniqueNoThrow<Xtc>(bookPath, "/.crosspoint");
    if (!xtc) {
      LOG_ERR("COVER", "OOM: cover XTC");
      return false;
    }
    return xtc->load() && xtc->generateThumbBmp(thumbPx);
  }
  return false;
}
