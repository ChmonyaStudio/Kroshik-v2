// MenuAI.cpp — llama.cpp local AI pages
#include "MenuAI.h"
#include "../Menu.h"
#include "../MenuStyle.h"
#include "../MenuAnim.h"
#include "../MenuIcons.h"
#include "../MenuWidgets.h"
#include "../MenuLang.h"
#include "../MenuNav.h"
#include "ChatEngine.h"

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>
#include <filesystem>
#include <string>
#include <vector>
#include <cstdio>

extern void Log(const char* text);

namespace Menu::AI {

    using namespace Style;
    using namespace W;

    static char  s_input[2048] = "";
    static bool  s_initStarted  = false;

    static std::string GetRagDir() { return "C:\\kroshikv2\\assets\\ai\\rag"; }

    void InitAsync() {
        if (s_initStarted) return;
        s_initStarted = true;
        ::AI::GetChat()->Init(GetRagDir());
    }

    void Shutdown() {
        ::AI::GetChat()->Shutdown();
    }

    // ---------- Page: Chat ----------
    void Page_Chat() {
        auto* chat = ::AI::GetChat();

        chat->PullNewMessages();

        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_CheckMark]);
        ImGui::TextUnformatted("AI CHAT (LLAMA.CPP LOCAL)");
        ImGui::PopStyleColor();

        ImGui::SameLine();
        ImGui::TextDisabled("llama.cpp");

        ImGui::SameLine(ImGui::GetWindowWidth() - 260);
        if (ImGui::Button("Clear History", ImVec2(120, 0))) chat->ClearHistory();
        ImGui::SameLine();
        if (ImGui::Button("Settings", ImVec2(80, 0))) Nav::SetPage(Nav::PAGE_AI_SETTINGS);

        ImGui::Dummy(ImVec2(0, 6));

        const float inputH = 60.f;
        float chatH = ImGui::GetContentRegionAvail().y - inputH - 12.f;
        if (chatH < 80.f) chatH = 80.f;

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0.42f));
        ImGui::BeginChild("##ai_chat", ImVec2(0, chatH), true);

        auto hist = chat->GetHistory();
        const std::string kUser = "You", kAi = "AI";

        for (auto& m : hist) {
            ImVec4 col = V4(m.role == "user" ? COLOR_INFO : (m.error ? COLOR_DANGER : TEXT_PRIMARY));
            ImGui::PushStyleColor(ImGuiCol_Text, col);

            const size_t MAX_PREVIEW = 4000;
            if (m.content.size() > MAX_PREVIEW) {
                std::string cut = m.content.substr(0, MAX_PREVIEW);
                cut += "\n...[truncated]";
                ImGui::TextWrapped("[%s] %s",
                    (m.role == "user" ? kUser.c_str() : kAi.c_str()),
                    cut.c_str());
            } else {
                ImGui::TextWrapped("[%s] %s",
                    (m.role == "user" ? kUser.c_str() : kAi.c_str()),
                    m.content.c_str());
            }

            ImGui::PopStyleColor();
            ImGui::Separator();
        }

        if (chat->IsBusy()) {
            std::string partial = chat->GetCurrentPartialReply();
            ImGui::PushStyleColor(ImGuiCol_Text, V4(TEXT_PRIMARY));
            if (partial.empty()) {
                static float sp = 0.f;
                sp += ImGui::GetIO().DeltaTime * 6.f;
                const char* fr[] = { "|", "/", "-", "\\" };
                ImGui::Text("[AI] думает %s", fr[((int)sp) & 3]);
            } else {
                static float blink = 0.f;
                blink += ImGui::GetIO().DeltaTime;
                const char* cursor = (fmodf(blink, 1.0f) < 0.5f) ? "|" : " ";
                ImGui::TextWrapped("[AI] %s%s", partial.c_str(), cursor);
            }
            ImGui::PopStyleColor();
            ImGui::Separator();
        }

        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 30.f)
            ImGui::SetScrollHereY(1.0f);

        ImGui::EndChild();
        ImGui::PopStyleColor();

        ImGui::Dummy(ImVec2(0, 4));
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 100);
        bool enter = ImGui::InputTextMultiline("##ai_input", s_input, sizeof(s_input),
            ImVec2(0, inputH - 4),
            ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CtrlEnterForNewLine);

        ImGui::SameLine();
        const bool busy = chat->IsBusy() || !chat->IsRunning();
        if (busy) ImGui::BeginDisabled();
        if ((ImGui::Button("Send", ImVec2(90, inputH - 4)) || enter) && s_input[0]) {
            chat->Send(std::string(s_input));
            s_input[0] = 0;
        }
        if (busy) ImGui::EndDisabled();

        ImGui::Dummy(ImVec2(0, 2));
        ImGui::TextDisabled("Enter = send. Ctrl+Enter = new line. Local inference via llama.cpp");
    }

    // ---------- Page: Settings ----------
    void Page_Settings() {
        auto* chat = ::AI::GetChat();

        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_CheckMark]);
        ImGui::TextUnformatted("AI SETTINGS (LLAMA.CPP)");
        ImGui::PopStyleColor();
        ImGui::Dummy(ImVec2(0, 8));

        Section("STATUS");
        StatRow("Backend", "llama.cpp (local)", U32(COLOR_SUCCESS));
        StatRow("Model", "qwen2.5-1.5b-instruct-q4_k_m.gguf", U32(TEXT_MUTED));
        StatRow("Engine", chat->IsRunning() ? "running" : "stopped",
            U32(chat->IsRunning() ? COLOR_SUCCESS : COLOR_DANGER));

        Section("MODEL");
        ImGui::TextWrapped("Place your GGUF model at: C:\\kroshikv2\\assets\\models\\qwen2.5-1.5b-instruct-q4_k_m.gguf");
        ImGui::Dummy(ImVec2(0, 4));
        ImGui::TextDisabled("Recommended: qwen2.5-1.5b-instruct-q4_k_m.gguf (~1.2 GB)");

        Section("ACTIONS");
        if (Btn("Clear History", ImVec2(-1, 26), BTN_DANGER))
            chat->ClearHistory();

        if (Btn("Reload Model", ImVec2(-1, 26), BTN_SECONDARY)) {
            chat->Shutdown();
            chat->Init(GetRagDir());
        }

        Section("PERFORMANCE");
        ImGui::TextWrapped("CPU threads: 6 | Context: 4096 | Batch: 512 | GPU offload: all layers");
    }

    // ---------- Page: Knowledge ----------
    void Page_Knowledge() {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_CheckMark]);
        ImGui::TextUnformatted("AI KNOWLEDGE BASE (RAG)");
        ImGui::PopStyleColor();
        ImGui::Dummy(ImVec2(0, 8));

        Section("RAG DOCUMENTS");
        ImGui::TextWrapped("Documents in %s are used as context for AI responses.", GetRagDir().c_str());
        ImGui::Dummy(ImVec2(0, 8));

        namespace fs = std::filesystem;
        std::string dir = GetRagDir();
        std::error_code ec;
        if (!fs::exists(dir, ec) || ec) {
            ImGui::TextColored(V4(COLOR_WARNING), "Directory not found: %s", dir.c_str());
            ImGui::TextDisabled("Create it and put .md/.txt files.");
            return;
        }

        int count = 0;
        try {
            for (auto it = fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec);
                 it != fs::directory_iterator(); it.increment(ec))
            {
                if (ec) { ec.clear(); continue; }
                if (!it->is_regular_file(ec) || ec) continue;
                auto ext = it->path().extension();
                if (ext != ".md" && ext != ".txt") continue;
                ImGui::BulletText("%s", it->path().filename().string().c_str());
                count++;
                if (count > 512) { ImGui::TextDisabled("..."); break; }
            }
        }
        catch (...) {}

        ImGui::Dummy(ImVec2(0, 8));
        ImGui::TextDisabled("Total documents: %d", count);
    }

} // namespace Menu::AI