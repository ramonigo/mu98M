#pragma once
namespace DevinQuestUI {
bool Is(const void* quest);
void Open(void* quest);
void Render(void* quest);
int Process(void* quest);
void Result(bool success);
}
