#include "tool_func.h"
std::string getCurrentDateTime()
{
	auto now = std::chrono::system_clock::now();
	std::time_t now_time = std::chrono::system_clock::to_time_t(now);

	std::tm local_tm;
	localtime_s(&local_tm, &now_time);

	std::ostringstream oss;
	oss << std::put_time(&local_tm, "%Y-%m-%d %H:%M:%S");
	return oss.str();
}
std::string gbk_to_utf8(const std::string& gbk_str) {
	using namespace boost::locale;
	generator gen;
	std::locale loc = gen("zh_CN.GBK");
	return conv::to_utf<char>(gbk_str, "GBK");
}

std::string utf8_to_gbk(const std::string& utf8_str) {
	int wide_len = MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, nullptr, 0);
	std::wstring wide_str(wide_len, 0);
	MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, &wide_str[0], wide_len);

	int gbk_len = WideCharToMultiByte(936, 0, wide_str.c_str(), -1, nullptr, 0, nullptr, nullptr);
	std::string gbk_str(gbk_len, 0);
	WideCharToMultiByte(936, 0, wide_str.c_str(), -1, &gbk_str[0], gbk_len, nullptr, nullptr);

	return gbk_str;
}