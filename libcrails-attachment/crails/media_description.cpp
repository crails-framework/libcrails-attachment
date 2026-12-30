#include "media_description.hpp"
#include <algorithm>
#include <charconv>
#include <set>

using namespace Crails;
using namespace std;

static unsigned int read_number(string_view text)
{
  unsigned int value = 0;
  const auto result = from_chars(text.data(), text.data() + text.size(), value);

  return result.ec == errc() && result.ptr == text.data() + text.size() ? value : 0;
}

static vector<string_view> cut(string_view text, char separator)
{
  vector<string_view> parts;
  size_t position;

  while ((position = text.find(separator)) != string_view::npos)
  {
    parts.push_back(text.substr(0, position));
    text.remove_prefix(position + 1);
  }
  parts.push_back(text);
  return parts;
}

MediaDescription MediaDescription::parse(string_view text)
{
  const auto parts = cut(text, '~');
  const auto dimensions = cut(parts.front(), 'x');
  MediaDescription description;

  if (dimensions.size() == 2 && read_number(dimensions[0]) && read_number(dimensions[1]))
  {
    description.width = read_number(dimensions[0]);
    description.height = read_number(dimensions[1]);
    for (size_t i = 1 ; i < parts.size() ; ++i)
    {
      const auto values = cut(parts[i], '-');

      description.lists.emplace_back(values.begin(), values.end());
    }
  }
  return description;
}

string MediaDescription::to_string() const
{
  string result = std::to_string(width) + 'x' + std::to_string(height);

  for (const auto& list : lists)
  {
    char separator = '~';

    for (const string& value : list)
    {
      result += separator + value;
      separator = '-';
    }
  }
  return result;
}

vector<unsigned int> MediaDescription::numbers(size_t list) const
{
  vector<unsigned int> result;

  if (list < lists.size())
  {
    for (const string& value : lists[list])
    {
      if (const unsigned int number = read_number(value))
        result.push_back(number);
    }
  }
  return result;
}

vector<unsigned int> MediaDescription::select_sizes(const vector<unsigned int>& requested, unsigned int size)
{
  set<unsigned int> selected;
  unsigned int largest = 0;

  for (const unsigned int value : requested)
  {
    largest = max(largest, value);
    if (value > 0 && value < size)
      selected.insert(value);
  }
  if (size > 0 && size <= largest)
    selected.insert(size);
  return vector<unsigned int>(selected.begin(), selected.end());
}
