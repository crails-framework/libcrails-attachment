#include <crails/attachment.hpp>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace std;
using namespace Crails;

static const filesystem::path root = filesystem::temp_directory_path() / "crails-attachment-test";
static const filesystem::path storage = root / "attachments";

class TestAttachment : public Attachment
{
public:
  TestAttachment() {}
  TestAttachment(const string& uid) : Attachment(uid) {}
  string get_store_path() const override { return storage.string(); }
  string get_url() const override { return "/attachments/" + get_filename(); }

  using Attachment::set_suffix;
  using Attachment::get_suffix;
  using Attachment::get_derived_filepath;
  using Attachment::get_derived_url;

  unsigned int links = 0;
protected:
  void after_link() override { links++; }
};

static void write(const filesystem::path& path, const string& contents = "contents")
{
  ofstream(path) << contents;
}

static string read(const filesystem::path& path)
{
  string contents;
  ifstream(path) >> contents;
  return contents;
}

static size_t count_files()
{
  return distance(filesystem::directory_iterator(storage), filesystem::directory_iterator());
}

static bool refuses(TestAttachment& attachment, const string& name)
{
  try { attachment.use_name(name); }
  catch (const exception&) { return true; }
  return false;
}

static void test_uid_parsing()
{
  TestAttachment simple("photo.image/png.png");
  assert(simple.get_name() == "photo");
  assert(simple.get_mimetype() == "image/png");
  assert(simple.get_extension() == "png");

  TestAttachment dotted_name("my.holiday.photo.image/png.png");
  assert(dotted_name.get_name() == "my.holiday.photo");
  assert(dotted_name.get_mimetype() == "image/png");

  const string odt = "application/vnd.oasis.opendocument.text";
  TestAttachment dotted_mimetype("report." + odt + ".odt");
  assert(dotted_mimetype.get_name() == "report");
  assert(dotted_mimetype.get_mimetype() == odt);
  assert(dotted_mimetype.get_extension() == "odt");

  assert(TestAttachment("unknown").get_name() == "unknown");
}

static void test_uploads()
{
  Params::File file;
  file.temporary_path = (root / "upload.tmp").string();
  file.name = "My Video.mov";
  file.mimetype = "video/quicktime";
  write(file.temporary_path, "first");

  TestAttachment attachment;
  attachment.use_uploaded_file(&file);
  const string name = attachment.get_name();
  assert(attachment == name + ".video/quicktime.mov");
  assert(read(attachment.get_filepath()) == "first");
  assert(TestAttachment(attachment).get_filepath() == attachment.get_filepath());

  // A new upload replaces the file and everything derived from it, keeping the name
  attachment.set_suffix("640x360");
  write(attachment.get_derived_filepath("poster.webp"));
  file.name = "other";
  write(file.temporary_path, "second");
  attachment.use_uploaded_file(&file);
  assert(attachment.get_name() == name);
  assert(attachment.get_extension() == "blob");
  assert(read(attachment.get_filepath()) == "second");
  assert(count_files() == 1);

  attachment.cleanup_files();
  assert(count_files() == 0);
  attachment.use_uploaded_file(nullptr);
  assert(attachment.empty());

  write(root / "source.txt", "copied");
  TestAttachment copy;
  copy.use_filesystem((root / "source.txt").string());
  assert(copy.get_extension() == "txt" && copy.get_mimetype() == "text/txt");
  assert(read(copy.get_filepath()) == "copied");
  copy.cleanup_files();
}

static void test_derived_files()
{
  TestAttachment attachment("video.video/mp4.mp4");
  TestAttachment neighbour("video2.video/mp4.mp4");
  write(attachment.get_filepath());
  write(neighbour.get_filepath());

  attachment.set_suffix("1920x1080~240-720");
  assert(attachment == "video~1920x1080~240-720.video/mp4.mp4");
  assert(attachment.get_suffix() == "1920x1080~240-720");
  assert(filesystem::exists(attachment.get_filepath()));
  assert(attachment.get_derived_url("v240.mp4") == "/attachments/video~1920x1080~240-720~v240.mp4");
  write(attachment.get_derived_filepath("v240.mp4"));

  // Renaming takes derived files along
  attachment.use_name("renamed");
  assert(attachment == "renamed~1920x1080~240-720.video/mp4.mp4");
  assert(filesystem::exists(attachment.get_filepath()));
  assert(filesystem::exists(attachment.get_derived_filepath("v240.mp4")));
  assert(count_files() == 3);
  for (const string name : {"video2", "a/b", "a~b", ""})
    assert(refuses(attachment, name));
  assert(attachment.get_name() == "renamed~1920x1080~240-720");

  // Changing the description removes what derived from the previous one
  attachment.set_suffix("640x360");
  assert(attachment == "renamed~640x360.video/mp4.mp4");
  assert(count_files() == 2);

  write(attachment.get_derived_filepath("v240.mp4"));
  attachment.cleanup_files();
  assert(count_files() == 1);
  neighbour.cleanup_files();
}

static void test_links()
{
  TestAttachment source("source.text/plain.txt");
  TestAttachment target("target.text/plain.txt");
  write(source.get_filepath(), "linked");

  target.link_to(source);
  assert(filesystem::is_symlink(target.get_filepath()));
  assert(read(target.get_filepath()) == "linked");
  assert(target.links == 1);
  target.cleanup_files();
  assert(filesystem::exists(source.get_filepath()));
  source.link_to(source); // must not replace the file with a link to itself
  assert(read(source.get_filepath()) == "linked");
  source.cleanup_files();
  assert(count_files() == 0);
}

int main()
{
  filesystem::remove_all(root);
  filesystem::create_directories(storage);
  test_uid_parsing();
  test_uploads();
  test_derived_files();
  test_links();
  filesystem::remove_all(root);
  cout << "OK" << endl;
  return 0;
}
