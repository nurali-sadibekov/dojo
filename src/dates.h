#pragma once
#include <string>

int daysIn(int year, int month);
int weekday(int year, int month, int day);
std::string dateKey(int year, int month, int day);
void today(int& year, int& month, int& day);
