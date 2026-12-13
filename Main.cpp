#include <Windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include "SDK.hpp"
#include "SDK/Engine_classes.hpp"
#include "SDK/Bacchus_classes.hpp"

// Basic.cpp was added to the VS project
// Engine_functions.cpp was added to the VS project


SDK::FTransform starting_transform = {0};
bool did_init_transform = false;



float base_scale = 1.0f;
float target_scale = base_scale;


float starting_offset = 0.100098;
float offset_per_scale = 100.0f;

float scale_per_alc_point = 0.03;

float scale_approach_speed = 0.001;


template<typename T>
void print_xyz(T v) {
    std::cout << "x: " << v.X << " y: " << v.Y << " z: " << v.Z << "\n";
}

void print_transform_info(SDK::FTransform t) {
    print_xyz(t.Translation);
    print_xyz(t.Scale3D);
}

float score_to_scale(int score) {
    return base_scale + static_cast<float>(score) * scale_per_alc_point;
}
float get_true_scale(float scale_now, float scale_target) {
    if (scale_target > scale_now - 0.001) {
        float diff = scale_target - scale_now;
        return scale_now + diff * scale_approach_speed;
    }
    else {
        return scale_target; // close enough
    }
}

SDK::FTransform get_transform_by_scale(float true_scale) {
    SDK::FTransform t = starting_transform;
    t.Translation.Z = 0.100098 - (true_scale - 1)* offset_per_scale;
    t.Scale3D.X = true_scale;
    t.Scale3D.Y = true_scale;
    t.Scale3D.Z = true_scale;
    return t;
}
bool StrStartsWith(std::string s, char c) {
    if (s.length() >= 1) {
        return s[0] == c;
    }
    return false;
}
void mod_init() {
        std::ifstream file("GrowDrinksConfig.txt");
        if (!file) {
            std::cout << "config now found, using defaults.\n";
            return;
        }
        std::string line;

        while (std::getline(file, line)) {
            if (!(StrStartsWith(line, '#') || line.length() == 0)) {
                std::cout << "Reading " << line << '\n';

                // Source - https://stackoverflow.com/a/10058725
// Posted by thelazydeveloper, modified by community. See post 'Timeline' for change history
// Retrieved 2026-12-12, License - CC BY-SA 4.0

                std::stringstream test(line);
                std::string segment;
                std::vector<std::string> seglist;

                while (std::getline(test, segment, '='))
                {
                    seglist.push_back(segment);
                }
                if (seglist.size() == 2) {
                    if (seglist[0] == "base_scale") {
                        base_scale = std::stof(seglist[1]);
                        target_scale = base_scale;
                    }
                    else if (seglist[0] == "starting_offset") {
                        starting_offset = std::stof(seglist[1]);
                    }
                    else if (seglist[0] == "offset_per_scale") {
                        offset_per_scale = std::stof(seglist[1]);
                    }
                    else if (seglist[0] == "scale_per_alc_point") {
                        scale_per_alc_point = std::stof(seglist[1]);
                    }
                    else if (seglist[0] == "scale_approach_speed") {
                        scale_approach_speed = std::stof(seglist[1]);
                    }

                }
                else {
                    std::cout << "Wrong line formatting. it must be `variable=val` no spaces.\n";
                }




            }
        }
}

void full_sweep() {

    SDK::UEngine* Engine = SDK::UEngine::GetEngine();
    if (!Engine) {
        return;
    }
    SDK::UWorld* World = SDK::UWorld::GetWorld();

    if (!World) {
        return;
    }
    SDK::ULevel* Level = World->PersistentLevel;
    if (!Level) {
        return;
    }
    SDK::TArray<SDK::AActor*>& Actors = Level->Actors;
    for (SDK::AActor* Actor : Actors)
    {
        if (Actor->IsA(SDK::ABCS_Drinker_Bartender::StaticClass())) {
            SDK::ABCS_Drinker_Bartender* drinker = static_cast<SDK::ABCS_Drinker_Bartender*>(Actor);

            SDK::FTransform t = drinker->GetTransform();
            if (!did_init_transform) {
                starting_transform = t;
            }
            int score = drinker->DrinkerStatus->AlcoholCurrent;
            target_scale = score_to_scale(score);
            float true_scale = get_true_scale(t.Scale3D.X, target_scale);
            t = get_transform_by_scale(true_scale);
            SDK::FHitResult hr = { 0 };
            
            drinker->K2_SetActorTransform(t, false, &hr, true);
            break;
        }
    }

}

DWORD MainThread(HMODULE Module)
{
    /* Code to open a console window */
    AllocConsole();
    FILE* Dummy;
    freopen_s(&Dummy, "CONOUT$", "w", stdout);
    freopen_s(&Dummy, "CONIN$", "r", stdin);

    mod_init();

    /* Functions returning "static" instances */

    while (true) {
        full_sweep();

        Sleep(100);

    }
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved)
{
    switch (reason)
    {
    case DLL_PROCESS_ATTACH:
        CreateThread(0, 0, (LPTHREAD_START_ROUTINE)MainThread, hModule, 0, 0);
        break;
    }

    return TRUE;
}
