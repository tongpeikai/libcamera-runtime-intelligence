// SPDX-License-Identifier: LGPL-2.1-or-later
// Standalone Linux media-controller topology inspection utility.
#include <linux/media.h>
#include <linux/videodev2.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

static bool ioctl_retry(int fd, unsigned long request, void *arg)
{
	int ret;
	do ret = ioctl(fd, request, arg); while (ret < 0 && errno == EINTR);
	return ret == 0;
}

static void json_string(std::ostream &out, const char *s)
{
	out << '"';
	for (; *s; ++s) {
		const unsigned char c = static_cast<unsigned char>(*s);
		switch (c) {
		case '"': case '\\': out << '\\' << c; break;
		case '\n': out << "\\n"; break;
		case '\r': out << "\\r"; break;
		case '\t': out << "\\t"; break;
		default:
			if (c < 0x20)
				out << "\\u00" << "0123456789abcdef"[(c >> 4) & 15]
					<< "0123456789abcdef"[c & 15];
			else
				out << c;
		}
	}
	out << '"';
}

static int inspect(const std::string &path)
{
	int fd = open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0) { std::cerr << "{\"status\":\"WARNING\",\"path\":"; json_string(std::cerr, path.c_str()); std::cerr << ",\"error\":\"" << std::strerror(errno) << "\"}\n"; return 2; }
	media_device_info info{};
	if (!ioctl_retry(fd, MEDIA_IOC_DEVICE_INFO, &info)) { std::cerr << "{\"status\":\"WARNING\",\"path\":"; json_string(std::cerr, path.c_str()); std::cerr << ",\"error\":\"MEDIA_IOC_DEVICE_INFO: " << std::strerror(errno) << "\"}\n"; close(fd); return 2; }
	std::cout << "{\"status\":\"PASS\",\"path\":"; json_string(std::cout, path.c_str());
	std::cout << ",\"driver\":"; json_string(std::cout, info.driver); std::cout << ",\"model\":"; json_string(std::cout, info.model);
	std::cout << ",\"entities\":[";
	bool first_entity = true;
	int topology_error = 0;
	unsigned int previous_id = 0;
	bool first_entity_query = true;
	for (;;) {
		media_entity_desc e{};
		e.id = (first_entity_query ? 0U : previous_id) | MEDIA_ENT_ID_FLAG_NEXT;
		if (!ioctl_retry(fd, MEDIA_IOC_ENUM_ENTITIES, &e)) {
			if (errno != EINVAL) topology_error = errno;
			break;
		}
		previous_id = e.id;
		first_entity_query = false;
		if (!first_entity)
			std::cout << ',';
		first_entity = false;
		std::cout << "{\"id\":" << e.id << ",\"name\":"; json_string(std::cout, e.name);
		std::cout << ",\"pads\":" << e.pads << ",\"links\":" << e.links;
		/* MEDIA_IOC_ENUM_LINKS returns the actual pads and links for this entity. */
		std::vector<media_pad_desc> pads(e.pads);
		std::vector<media_link_desc> links(e.links);
		media_links_enum le{}; le.entity = e.id; le.pads = pads.data(); le.links = links.data();
		if (ioctl_retry(fd, MEDIA_IOC_ENUM_LINKS, &le)) {
			std::cout << ",\"topology\":{\"pads\":[";
			for (unsigned int i = 0; i < e.pads; ++i) { if (i) std::cout << ','; std::cout << "{\"index\":" << pads[i].index << ",\"flags\":" << pads[i].flags << "}"; }
			std::cout << "],\"links\":[";
			for (unsigned int i = 0; i < e.links; ++i) { if (i) std::cout << ','; std::cout << "{\"source_entity\":" << le.links[i].source.entity << ",\"source_pad\":" << le.links[i].source.index << ",\"sink_entity\":" << le.links[i].sink.entity << ",\"sink_pad\":" << le.links[i].sink.index << ",\"flags\":" << le.links[i].flags << ",\"enabled\":" << ((le.links[i].flags & MEDIA_LNK_FL_ENABLED) ? "true" : "false") << "}"; }
			std::cout << "]}";
		} else if (!topology_error) {
			topology_error = errno;
			std::cout << ",\"topology_error\":\"MEDIA_IOC_ENUM_LINKS: ";
			json_string(std::cout, std::strerror(topology_error));
			std::cout << '"';
		}
		std::cout << "}";
	}
	if (topology_error) {
		std::cout << ",\"error\":\"topology ioctl failed: ";
		json_string(std::cout, std::strerror(topology_error));
		std::cout << '"';
	}
	std::cout << "]}" << std::endl;
	close(fd);
	return topology_error ? 2 : 0;
}

int main(int argc, char **argv)
{
	if (argc != 2) { std::cerr << "usage: media-topology-doctor /dev/mediaN\n"; return 64; }
	return inspect(argv[1]);
}
