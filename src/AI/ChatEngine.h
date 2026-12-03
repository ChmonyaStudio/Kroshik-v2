// ChatEngine.h — llama.cpp wrapper (backwards compatible interface)
#pragma once
#include <string>
#include <vector>
#include <mutex>
#include <atomic>
#include <thread>
#include <chrono>
#include "LlamaEngine.h"

namespace AI {

    using ChatMessage = LlamaMessage;

    class ChatEngine {
    public:
        ChatEngine() = default;
        ~ChatEngine() { Shutdown(); }
        ChatEngine(const ChatEngine&) = delete;
        ChatEngine& operator=(const ChatEngine&) = delete;

        bool Init(const std::string& ragDir) {
            // Model path - look for GGUF model in assets
            std::string modelPath = "C:\\kroshikv2\\assets\\models\\qwen2.5-1.5b-instruct-q4_k_m.gguf";
            return GetLlamaEngine()->Init(modelPath, ragDir);
        }

        void Shutdown() { GetLlamaEngine()->Shutdown(); }
        bool IsRunning() const { return GetLlamaEngine()->IsRunning(); }

        void Send(const std::string& userText) { GetLlamaEngine()->Send(userText); }

        std::vector<ChatMessage> PullNewMessages() { return GetLlamaEngine()->PullNewMessages(); }

        std::vector<ChatMessage> GetHistory() { return GetLlamaEngine()->GetHistory(); }

        void ClearHistory() { GetLlamaEngine()->ClearHistory(); }

        std::string GetCurrentPartialReply() { return GetLlamaEngine()->GetCurrentPartialReply(); }
        bool IsBusy() const { return GetLlamaEngine()->IsBusy(); }

    private:
        // All implementation delegated to LlamaEngine
    };

    inline ChatEngine* GetChat() {
        static ChatEngine g_chat;
        return &g_chat;
    }

} // namespace AI