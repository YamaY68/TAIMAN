#include"AnimNotify.h"
#include<fstream>
#include"../../../../Library/json.hpp"
using json = nlohmann::json;

std::vector<AnimNotify>LoadNotifes(const std::string& path)
{
	std::vector<AnimNotify>out;
	std::ifstream ifs(path);
	if (!ifs)return out;

	json j = json::parse(ifs, nullptr, false);
	if (j.is_discarded())return out;

	for (auto& clip : j.value("clips", json::array()))
	{
		for (auto& n : clip.value("notifies", json::array()))
		{
			AnimNotify a;
			a.name = n.value("name", "");
			a.arg = n.value("arg", "");
			if (n.contains("timeRate"))
			{
				// instant：開始＝終了の一点
				a.startRate = n.value("timeRate", 0.0f);
				a.endRate = a.startRate;
			}
			else
			{
				a.startRate = n.value("startRate", 0.0f);
				a.endRate = n.value("endRate", a.startRate);
			}
			out.push_back(a);
		}
	}
	return out;
}