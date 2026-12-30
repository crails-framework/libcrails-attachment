#ifndef  CRAILS_ATTACHMENT_HPP
# define CRAILS_ATTACHMENT_HPP

# include <crails/params.hpp>
# include <vector>

namespace Crails
{
  class Attachment : public std::string
  {
  public:
    static constexpr char separator = '~';

    Attachment() {}
    Attachment(const std::string& uid);
    virtual ~Attachment() {}

    const std::string& get_name() const { return name; }
    const std::string& get_extension() const { return extension; }
    const std::string& get_mimetype() const { return mimetype; }

    void use_uploaded_file(const Crails::Params::File* file);
    void use_filesystem(const std::string&);
    void use_name(const std::string&);
    void link_to(const Attachment&);

    virtual void cleanup_files();

    virtual std::string get_store_path() const;
    virtual std::string get_url() const;
    std::string get_filepath() const;

  protected:
    std::string get_filename() const;
    void        new_uid();
    void        generate_uid();
    // What follows the first separator of the name describes the file: it is replaced along with it.
    // `set_suffix` renames the file, hence changes the uid.
    void        set_suffix(const std::string&);
    std::string get_suffix() const;
    std::string get_derived_filepath(const std::string& filename) const;
    std::string get_derived_url(const std::string& filename) const;
    void        remove_derived_files() const;
    virtual void after_link() {}

    std::string name, extension, mimetype;

  private:
    std::vector<std::string> find_derived_files() const;
    void rename_to(const std::string& new_name);
  };
}

#endif
