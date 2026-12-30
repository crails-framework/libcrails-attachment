#include <crails/media_description.hpp>
#include <cassert>
#include <iostream>

using namespace std;
using namespace Crails;

int main()
{
  const auto video = MediaDescription::parse("1920x1080~240-720~mp4-webm");

  assert(video.width == 1920 && video.height == 1080);
  assert(video.lists.size() == 2);
  assert((video.numbers(0) == vector<unsigned int>{240, 720}));
  assert((video.lists[1] == vector<string>{"mp4", "webm"}));
  assert(video.numbers(1).empty() && video.numbers(2).empty());
  assert(video.to_string() == "1920x1080~240-720~mp4-webm");

  for (const string invalid : {"", "photo", "1920", "1920x", "x1080", "0x10", "10x10x10", "-1x10", "10ax10"})
  {
    const auto description = MediaDescription::parse(invalid);

    assert(description.width == 0 && description.height == 0 && description.lists.empty());
  }

  assert((MediaDescription::select_sizes({640, 320, 640, 1920}, 1000) == vector<unsigned int>{320, 640, 1000}));
  assert((MediaDescription::select_sizes({320, 640}, 2000) == vector<unsigned int>{320, 640}));
  assert((MediaDescription::select_sizes({320, 640}, 100) == vector<unsigned int>{100}));
  assert(MediaDescription::select_sizes({}, 100).empty());
  assert(MediaDescription::select_sizes({0}, 100).empty());

  cout << "OK" << endl;
  return 0;
}
