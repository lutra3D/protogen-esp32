#pragma once

class StreamingListener {
public:
  virtual void onStreamingChanged(bool) {}

protected:
  ~StreamingListener() = default;
};
