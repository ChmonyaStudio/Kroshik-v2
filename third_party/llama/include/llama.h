// llama.h — minimal header matching the provided llama.dll exports
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Types
typedef struct llama_model llama_model;
typedef struct llama_context llama_context;
typedef struct llama_token_data llama_token_data;
typedef struct llama_token_data_array llama_token_data_array;
typedef struct llama_batch llama_batch;
typedef struct llama_sampler llama_sampler;
typedef struct llama_sampler_chain_params llama_sampler_chain_params;
typedef struct llama_sampler_params llama_sampler_params;
typedef struct llama_model_params llama_model_params;
typedef struct llama_context_params llama_context_params;
typedef int llama_token;
typedef int llama_pos;
typedef int llama_seq_id;

// llama_batch definition
struct llama_batch {
    int n_tokens;
    int* token;
    llama_pos* pos;
    int* n_seq_id;
    llama_seq_id** seq_id;
    int* logits;
};

// llama_sampler_chain_params definition
struct llama_sampler_chain_params {
    bool no_perf;
};

// Error codes
enum llama_error {
    LLAMA_ERROR_NONE = 0,
    LLAMA_ERROR_UNKNOWN = -1,
};

// Backend
void llama_backend_init(void);
void llama_backend_init_with_args(int argc, char** argv);
void llama_backend_free(void);
void llama_numa_init(int strategy);

// Model
struct llama_model_params {
    int n_gpu_layers;
    int split_mode;
    int main_gpu;
    bool use_mmap;
    bool use_mlock;
    bool check_tensors;
    const char* kv_overrides;
    int progress_callback;
    void* progress_callback_user_data;
};

llama_model_params llama_model_default_params(void);
llama_model* llama_load_model_from_file(const char* path_model, llama_model_params params);
void llama_free_model(llama_model* model);
int llama_model_n_params(const llama_model* model);
size_t llama_model_size(const llama_model* model);
int llama_model_quantize(const char* fname_inp, const char* fname_out, void* params);
int llama_n_vocab(const llama_model* model);
int llama_n_embd(const llama_model* model);
int llama_n_layer(const llama_model* model);
int llama_n_head(const llama_model* model);
int llama_n_ctx_train(const llama_model* model);
int llama_rope_type(const llama_model* model);
float llama_rope_freq_scale_train(const llama_model* model);
const char* llama_model_desc(const llama_model* model, char* buf, size_t buf_size);
int llama_model_meta_count(const llama_model* model);
const char* llama_model_meta_key_by_index(const llama_model* model, int i);
const char* llama_model_meta_val_str(const llama_model* model, const char* key);
int llama_model_meta_val_str_by_index(const llama_model* model, int i, char* buf, size_t buf_size);
bool llama_model_has_encoder(const llama_model* model);
bool llama_model_has_decoder(const llama_model* model);
int llama_model_decoder_start_token(const llama_model* model);
llama_token llama_token_bos(const llama_model* model);
llama_token llama_token_eos(const llama_model* model);
llama_token llama_token_cls(const llama_model* model);
llama_token llama_token_nl(const llama_model* model);
llama_token llama_token_pad(const llama_model* model);
llama_token llama_token_eot(const llama_model* model);
llama_token llama_token_fim_pre(const llama_model* model);
llama_token llama_token_fim_suf(const llama_model* model);
llama_token llama_token_fim_mid(const llama_model* model);
llama_token llama_token_fim_pad(const llama_model* model);
llama_token llama_token_fim_rep(const llama_model* model);
llama_token llama_token_middle(const llama_model* model);
llama_token llama_token_sep(const llama_model* model);
llama_token llama_token_prefix(const llama_model* model);
llama_token llama_token_suffix(const llama_model* model);

// Context
struct llama_context_params {
    int n_ctx;
    int n_batch;
    int n_ubatch;
    int n_seq_max;
    int n_threads;
    int n_threads_batch;
    float rope_scaling_type;
    float rope_freq_base;
    float rope_freq_scale;
    float yarn_ext_factor;
    float yarn_attn_factor;
    float yarn_beta_fast;
    float yarn_beta_slow;
    float yarn_orig_ctx;
    int defrag_thold;
    bool embeddings;
    bool offload_kqv;
    bool flash_attn;
    void* logits_all;
    void* no_perf;
    void* no_mmap;
    void* no_mlock;
};

llama_context_params llama_context_default_params(void);
llama_context* llama_new_context_with_model(llama_model* model, llama_context_params params);
llama_model* llama_get_model(const llama_context* ctx);
void llama_free(llama_context* ctx);
void llama_set_n_threads(llama_context* ctx, int n_threads, int n_threads_batch);
int llama_n_ctx(const llama_context* ctx);
int llama_n_batch(const llama_context* ctx);
int llama_n_ubatch(const llama_context* ctx);
int llama_n_seq_max(const llama_context* ctx);
int llama_n_threads(const llama_context* ctx);
int llama_n_threads_batch(const llama_context* ctx);
int llama_decode(llama_context* ctx, llama_batch batch);
llama_token llama_sampler_sample(llama_sampler* smpl, llama_context* ctx, int idx);
float* llama_get_logits(llama_context* ctx);
float* llama_get_logits_ith(llama_context* ctx, int i);
int llama_get_kv_cache_token_count(const llama_context* ctx);
int llama_get_kv_cache_used_cells(const llama_context* ctx);
void llama_kv_cache_clear(llama_context* ctx);
bool llama_kv_cache_can_shift(const llama_context* ctx);
void llama_kv_cache_seq_add(llama_context* ctx, llama_seq_id seq_id, llama_pos p0, llama_pos p1);
void llama_kv_cache_seq_cp(llama_context* ctx, llama_seq_id seq_id_src, llama_seq_id seq_id_dst, llama_pos p0, llama_pos p1);
void llama_kv_cache_seq_div(llama_context* ctx, llama_seq_id seq_id_src, llama_seq_id seq_id_dst, llama_pos p0, llama_pos p1);
void llama_kv_cache_seq_keep(llama_context* ctx, llama_seq_id seq_id, llama_pos p0, llama_pos p1);
void llama_kv_cache_seq_rm(llama_context* ctx, llama_seq_id seq_id, llama_pos p0, llama_pos p1);
llama_pos llama_kv_cache_seq_pos_max(const llama_context* ctx, llama_seq_id seq_id);
int llama_synchronize(const llama_context* ctx);

// Batch
llama_batch llama_batch_init(int n_tokens, int embd, int n_seq_max);
void llama_batch_free(llama_batch batch);
llama_batch llama_batch_get_one(llama_token* tokens, llama_pos pos, llama_seq_id seq_id, bool logits);

// Tokenization
int llama_tokenize(const llama_model* model, const char* text, int text_len, llama_token* tokens, int n_max_tokens, bool add_special, bool parse_special);
int llama_token_to_piece(const llama_model* model, llama_token token, char* buf, int length, int lstrip, bool special);
int llama_token_get_text(const llama_model* model, llama_token token, char* buf, int length);
int llama_token_get_attr(const llama_model* model, llama_token token);
bool llama_token_is_eog(const llama_model* model, llama_token token);
int llama_vocab_type(const llama_model* model);
int llama_n_vocab(const llama_model* model);
int llama_add_bos_token(const llama_model* model);
int llama_add_eos_token(const llama_model* model);

// Sampler
llama_sampler* llama_sampler_chain_init(llama_sampler_chain_params params);
llama_sampler_chain_params llama_sampler_chain_default_params(void);
void llama_sampler_chain_add(llama_sampler* chain, llama_sampler* smpl);
llama_sampler* llama_sampler_chain_get(llama_sampler* chain, int i);
int llama_sampler_chain_n(const llama_sampler* chain);
void llama_sampler_chain_remove(llama_sampler* chain, int i);
void llama_sampler_free(llama_sampler* smpl);
llama_sampler* llama_sampler_clone(const llama_sampler* smpl);
llama_token llama_sampler_sample(llama_sampler* smpl, llama_context* ctx, int idx);
void llama_sampler_accept(llama_sampler* smpl, llama_token token);
void llama_sampler_apply(llama_sampler* smpl, llama_token_data_array* cur);
void llama_sampler_reset(llama_sampler* smpl);
uint32_t llama_sampler_get_seed(llama_sampler* smpl);
const char* llama_sampler_name(const llama_sampler* smpl);

llama_sampler* llama_sampler_init_top_k(int k);
llama_sampler* llama_sampler_init_top_p(float p, int min_keep);
llama_sampler* llama_sampler_init_temp(float temp);
llama_sampler* llama_sampler_init_min_p(float p);
llama_sampler* llama_sampler_init_greedy(void);
llama_sampler* llama_sampler_init_dist(int seed);
llama_sampler* llama_sampler_init_mirostat(float tau, float eta, int m);
llama_sampler* llama_sampler_init_mirostat_v2(float tau, float eta, int m);
llama_sampler* llama_sampler_init_xtc(float probability, float tolerance, int min_keep, uint32_t seed);

// Embeddings
float* llama_get_embeddings(const llama_context* ctx);
float* llama_get_embeddings_ith(const llama_context* ctx, int i);
float* llama_get_embeddings_seq(const llama_context* ctx, int i);

// Logging
void llama_log_set(void (*log_callback)(int level, const char* text, void* user_data), void* user_data);

// Perf
void llama_perf_context_print(const llama_context* ctx);
void llama_perf_context_reset(const llama_context* ctx);
void llama_perf_sampler_print(const llama_sampler* smpl);
void llama_perf_sampler_reset(const llama_sampler* smpl);

#ifdef __cplusplus
}
#endif