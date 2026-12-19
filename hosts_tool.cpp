#include <windows.h>
#include <shlobj.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")

std::string trim(const std::string& s) {
	size_t b = s.find_first_not_of(" \t\r\n");
	if (b == std::string::npos) return "";
	size_t e = s.find_last_not_of(" \t\r\n");
	return s.substr(b, e - b + 1);
}

bool isAdmin() {
	BOOL isAdmin = FALSE;
	PSID adminGroup = NULL;
	SID_IDENTIFIER_AUTHORITY ntAuthority = SECURITY_NT_AUTHORITY;
	if (AllocateAndInitializeSid(&ntAuthority, 2, SECURITY_BUILTIN_DOMAIN_RID,
								 DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &adminGroup)) {
		CheckTokenMembership(NULL, adminGroup, &isAdmin);
		FreeSid(adminGroup);
	}
	return isAdmin == TRUE;
}

void runCommand(const std::string& cmd) {
	system(cmd.c_str());
}

void flushDNS() {
	runCommand("ipconfig /flushdns > nul 2>&1");
}

bool updateHosts(const std::string& ip, const std::string& domain) {
	const char* hostsPath = "C:\\Windows\\System32\\drivers\\etc\\hosts";
	std::ifstream in(hostsPath);
	if (!in) {
		std::cerr << "无法打开 hosts 文件，请确认权限。\n";
		return false;
	}
	
	std::vector<std::string> lines;
	std::string line;
	while (std::getline(in, line)) {
		lines.push_back(line);
	}
	in.close();
	
	std::string target = ip + " " + domain;
	bool found = false;
	
	for (auto& l : lines) {
		std::string t = trim(l);
		if (t.empty() || t[0] == '#') continue;
		
		std::istringstream iss(t);
		std::string first, second;
		iss >> first >> second;
		
		if (second == domain) {
			l = target;
			found = true;
		}
	}
	
	if (!found) {
		lines.push_back(target);
	}
	
	// 备份原 hosts
	CopyFileA(hostsPath, "C:\\Windows\\System32\\drivers\\etc\\hosts.bak", FALSE);
	
	std::ofstream out(hostsPath, std::ios::trunc);
	if (!out) {
		std::cerr << "无法写入 hosts 文件，请以管理员身份运行。\n";
		return false;
	}
	
	for (const auto& l : lines) {
		out << l << "\n";
	}
	out.close();
	
	flushDNS();
	std::cout << "已更新 hosts: " << target << "\n";
	return true;
}

int main(int argc, char* argv[]) {
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
	
	std::string ip, domain;
	
	for (int i = 1; i < argc; ++i) {
		std::string arg = argv[i];
		if ((arg == "--ip" || arg == "-ip") && i + 1 < argc) {
			ip = argv[++i];
		} else if ((arg == "--yu" || arg == "-yu") && i + 1 < argc) {
			domain = argv[++i];
		}
	}
	
	if (ip.empty() || domain.empty()) {
		std::cerr << "用法: hosts_tool.exe --ip <IP地址> --yu <域名>\n";
		std::cerr << "示例: hosts_tool.exe --ip 104.21.94.5 --yu winrxluntan.top\n";
		system("pause");
		return 1;
	}
	
	if (!isAdmin()) {
		std::cerr << "需要管理员权限。\n";
		std::cerr << "请右键以管理员身份运行，或使用: runas /user:Administrator hosts_tool.exe ...\n";
		system("pause");
		return 1;
	}
	
	if (!updateHosts(ip, domain)) {
		return 1;
	}
	
	std::cout << "完成，DNS缓存已刷新。\n";
	system("pause");
	return 0;
}
