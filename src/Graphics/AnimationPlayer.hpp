#pragma once

#include <LittleFS.h>
#include "AnimationStream.hpp"

class AnimationPlayer
{
public:
  enum class Result { Waiting, Rendered, Unavailable };

  void reset()
  {
    file_.close();
    path_.clear();
    delayMs_ = 0;
  }

  template<class BeginFrame, class DrawRun>
  Result update(const String &path, BeginFrame beginFrame, DrawRun drawRun)
  {
    const uint32_t now = millis();
    const bool changed = path != path_;
    if (!changed && now - started_ < delayMs_) return Result::Waiting;

    started_ = now;
    delayMs_ = 1000; // Back off on missing or corrupt files.
    if (changed || !file_)
    {
      file_.close();
      path_ = path;
      if (path.isEmpty()) return Result::Unavailable;
      file_ = LittleFS.open(path, FILE_READ);
      if (!file_ || !stream_.begin(file_))
      {
        file_.close();
        return Result::Unavailable;
      }
    }
    else if (stream_.finished() && (!file_.seek(0) || !stream_.begin(file_)))
    {
      file_.close();
      return Result::Unavailable;
    }

    beginFrame(stream_.width(), stream_.height());
    uint32_t duration;
    if (!stream_.frame(file_, duration, drawRun))
    {
      file_.close();
      return Result::Unavailable;
    }
    delayMs_ = duration;
    return Result::Rendered;
  }

private:
  File file_;
  AnimationStream stream_;
  String path_;
  uint32_t started_ = 0;
  uint32_t delayMs_ = 0;
};
