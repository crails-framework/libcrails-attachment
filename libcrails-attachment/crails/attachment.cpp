#include "attachment.hpp"
#include <crails/utils/random_string.hpp>
#include <filesystem>
#include <crails/logger.hpp>
#include <crails/server.hpp>
#include <crails/mimetype.hpp>

using namespace std;
using namespace Crails;

// The uid is `<name>.<mimetype>.<extension>`. Both the name and the mimetype may hold
// dots: the mimetype starts at the last dot before its '/'.
Attachment::Attachment(const string& uid) : std::string(uid)
{
  const auto extension_dot = uid.rfind('.');
  const auto slash = uid.find('/');
  auto mimetype_dot = string::npos;

  if (extension_dot != string::npos && extension_dot > 0)
    mimetype_dot = uid.rfind('.', slash < extension_dot ? slash : extension_dot - 1);
  if (mimetype_dot != string::npos)
  {
    name      = uid.substr(0, mimetype_dot);
    mimetype  = uid.substr(mimetype_dot + 1, extension_dot - mimetype_dot - 1);
    extension = uid.substr(extension_dot + 1);
  }
  else
    name = uid;
}

static string find_extension_in_filename(const string& value)
{
  string extension = filesystem::path(value).extension().string();

  return extension.length() ? extension.substr(1) : string("blob");
}

void Attachment::use_filesystem(const std::string& filepath)
{
  if (filesystem::exists(filepath))
  {
    if (length() > 0)
      cleanup_files();
    name = name.substr(0, name.find(separator));
    extension = find_extension_in_filename(filepath);
    mimetype = ::get_mimetype(filepath);
    generate_uid();
    logger << Logger::Info << "storing attachment at " << get_filepath() << Logger::endl;
    filesystem::create_directories(get_store_path());
    filesystem::copy_file(filepath, get_filepath());
  }
}

void Attachment::link_to(const Attachment& other)
{
  if (length() > 0 && get_filepath() != other.get_filepath())
  {
    error_code status;

    cleanup_files();
    filesystem::create_symlink(other.get_filepath(), get_filepath(), status);
    if (status)
    {
      throw boost_ext::runtime_error(
        "failed to create symlink: " + status.message()
      );
    }
    after_link();
  }
}

void Attachment::use_uploaded_file(const Crails::Params::File* file)
{
  if (file)
  {
    if (length() > 0)
      cleanup_files();
    name = name.substr(0, name.find(separator));
    extension = find_extension_in_filename(file->name);
    mimetype = file->mimetype;
    generate_uid();
    logger << Logger::Info << "storing attachment at " << get_filepath() << Logger::endl;
    filesystem::create_directories(get_store_path());
    filesystem::copy_file(file->temporary_path, get_filepath());
  }
  else
    std::string::operator=("");
}

void Attachment::cleanup_files()
{
  auto path = get_filepath();

  if (filesystem::is_regular_file(path) || filesystem::is_symlink(path))
    filesystem::remove(path);
  filesystem::remove(path + ".tmp");
  remove_derived_files();
}

void Attachment::new_uid()
{
  name = "";
  generate_uid();
}

void Attachment::generate_uid()
{
  std::string       charset("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890");
  std::stringstream stream;

  if (name.length())
    stream << name;
  else
  {
    stream << std::time(0) << '_';
    stream << generate_random_string(charset, 5);
  }
  name = stream.str();
  std::string::operator=(stream.str() + '.' + mimetype + '.' + extension);
}

std::string Attachment::get_store_path() const
{
  auto public_paths = Server::singleton::require().get_public_paths();

  if (!public_paths.size())
    throw boost_ext::runtime_error("No public paths found for storing attachments.");
  return *public_paths.begin() + "/attachments";
}

std::string Attachment::get_url() const
{
  auto public_paths = Server::singleton::require().get_public_paths();
  std::string store_path = get_store_path();
  std::string url;

  for (auto public_path : public_paths)
  {
    if (store_path.find(public_path) == 0)
    {
      url = get_filepath().substr(public_path.length());
      break ;
    }
  }
  if (!url.length())
    throw boost_ext::runtime_error("Attachment does not have any URL.");
  if (url[0] == '/')
    return url;
  return '/' + url;
}

std::string Attachment::get_filepath() const
{
  return get_store_path() + '/' + get_filename();
}

std::string Attachment::get_filename() const
{
  return name + '.' + extension;
}

static bool is_taken(const string& directory, const string& name)
{
  error_code error;

  for (const auto& entry : filesystem::directory_iterator(directory, error))
  {
    const string filename = entry.path().filename().string();

    if (filename.rfind(name + '.', 0) == 0 || filename.rfind(name + Attachment::separator, 0) == 0)
      return true;
  }
  return false;
}

void Attachment::use_name(const std::string& value)
{
  if (value.empty() || value.find_first_of("/~") != string::npos)
    throw boost_ext::invalid_argument("invalid attachment name `" + value + '`');
  if (value != name.substr(0, name.find(separator)))
  {
    if (is_taken(get_store_path(), value))
      throw boost_ext::runtime_error("an attachment named `" + value + "` already exists");
    rename_to(value + (get_suffix().empty() ? string() : separator + get_suffix()));
  }
}

void Attachment::rename_to(const std::string& new_name)
{
  const string old_path = get_filepath();
  const vector<string> derived_files = find_derived_files();
  const size_t prefix_length = name.length();

  name = new_name;
  filesystem::rename(old_path, get_filepath());
  for (const string& file : derived_files)
  {
    const string rest = filesystem::path(file).filename().string().substr(prefix_length);

    filesystem::rename(file, get_store_path() + '/' + name + rest);
  }
  std::string::operator=(name + '.' + mimetype + '.' + extension);
}

void Attachment::set_suffix(const std::string& suffix)
{
  remove_derived_files();
  rename_to(name.substr(0, name.find(separator)) + separator + suffix);
}

string Attachment::get_suffix() const
{
  const auto position = name.find(separator);

  return position == string::npos ? string() : name.substr(position + 1);
}

string Attachment::get_derived_filepath(const std::string& filename) const
{
  return get_store_path() + '/' + name + separator + filename;
}

string Attachment::get_derived_url(const std::string& filename) const
{
  const string url = get_url();

  return url.substr(0, url.rfind('/') + 1) + name + separator + filename;
}

// This reads the whole directory: for deletions and renames, never for rendering
vector<string> Attachment::find_derived_files() const
{
  vector<string> files;
  error_code error;

  if (!name.empty())
  {
    for (const auto& entry : filesystem::directory_iterator(get_store_path(), error))
    {
      if (entry.path().filename().string().rfind(name + separator, 0) == 0)
        files.push_back(entry.path().string());
    }
  }
  return files;
}

void Attachment::remove_derived_files() const
{
  for (const string& file : find_derived_files())
  {
    error_code error;

    filesystem::remove(file, error);
  }
}
