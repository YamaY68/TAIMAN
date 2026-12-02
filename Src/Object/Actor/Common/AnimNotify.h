#pragma once
#include<string>
#include<vector>

struct AnimNotify
{
	std::string name;
	std::string arg;
	float startRate = 0.0f;
	float endRate = 0.0f;
};

std::vector<AnimNotify>LoadNotifes(const std::string& path);