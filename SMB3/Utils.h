#pragma once

#include <Windows.h>
#include <string>
#include <vector>

using namespace std;

vector<string> split(string line, string delimeter = "\t");
wstring ToWSTR(string st);
LPCWSTR ToLPCWSTR(string st);
