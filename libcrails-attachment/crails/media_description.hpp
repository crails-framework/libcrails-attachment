#ifndef  CRAILS_MEDIA_DESCRIPTION_HPP
# define CRAILS_MEDIA_DESCRIPTION_HPP

# include <string>
# include <string_view>
# include <vector>

namespace Crails
{
  struct MediaDescription
  {
    unsigned int width = 0;
    unsigned int height = 0; // zeros if there is no description
    std::vector<std::vector<std::string>> lists;

    operator std::string() const { return to_string(); }

    static MediaDescription parse(std::string_view);
    std::string to_string() const;
    std::vector<unsigned int> numbers(std::size_t list) const;

    static std::vector<unsigned int> select_sizes(const std::vector<unsigned int>& requested, unsigned int size);
  };
}

#endif
