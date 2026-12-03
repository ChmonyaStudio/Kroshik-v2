// LlamaEngine.h — llama.cpp wrapper for local AI
#pragma once

#include <string>
#include <vector>
#include <mutex>
#include <thread>
#include <atomic>
#include <queue>
#include <functional>

namespace AI {

struct LlamaMessage {
    std::string role;
    std::string content;
    bool error = false;
    int id = 0;
};

class LlamaEngine {
public:
    LlamaEngine();
    ~LlamaEngine();

    bool Init(const std::string& modelPath, const std::string& ragDir = "");
    void Shutdown();

    void Send(const std::string& text);
    std::vector<LlamaMessage> PullNewMessages();
    std::vector<LlamaMessage> GetHistory();
    void ClearHistory();
    std::string GetCurrentPartialReply();
    bool IsRunning() const { return m_running.load(); }
    bool IsBusy() const { return m_busy.load(); }

private:
    struct RAGDoc {
        std::string text;
        std::vector<float> embed;
    };

    void Worker();
    static std::vector<float> SimpleEmbed(const std::string& s);
    static float CosSim(const std::vector<float>& a, const std::vector<float>& b);
    void LoadRAG(const std::string& dir);
    std::string RetrieveRAG(const std::string& query, int topK = 4);

    // Threading
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_busy{false};
    std::thread m_thread;
    std::mutex m_inMutex, m_outMutex, m_histMutex, m_partialMutex;
    std::queue<std::string> m_inQueue;
    std::vector<LlamaMessage> m_outQueue;
    std::vector<LlamaMessage> m_history;
    std::string m_partialReply;
    std::atomic<int> m_nextId{1};

    // RAG
    std::vector<RAGDoc> m_rag;

    // System prompt
    static const char* SYSTEM_PROMPT;
};

LlamaEngine* GetLlamaEngine();

} // namespace AI