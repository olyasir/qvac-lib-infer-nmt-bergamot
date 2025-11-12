#pragma once

#include <memory>
#include <string>
#include <vector>

// Forward declare bergamot types
namespace marian {
namespace bergamot {
class BlockingService;
class TranslationModel;
class Response;
struct ResponseOptions;
} // namespace bergamot
} // namespace marian

// Wrapper for bergamot translator
struct bergamot_context {
  std::shared_ptr<marian::bergamot::BlockingService> service;
  std::shared_ptr<marian::bergamot::TranslationModel> model;

  // Runtime statistics
  double total_encode_time = 0.0;
  double total_decode_time = 0.0;
  int total_tokens = 0;

  // Configuration parameters
  int beam_size = 1;
  bool normalize = false;
  int max_length_factor = 2;
};

struct bergamot_params {
  bool use_gpu = false;
  int num_workers = 1;
  int cache_size = 0;
};

// Initialize bergamot context from model path
bergamot_context* bergamot_init(const char* model_path, const bergamot_params& params);

// Translate text
std::string bergamot_translate(bergamot_context* ctx, const char* input);

// Get runtime statistics
int bergamot_get_runtime_stats(
    bergamot_context* ctx,
    double* encode_time,
    double* decode_time,
    int* total_tokens);

// Reset runtime statistics
void bergamot_reset_runtime_stats(bergamot_context* ctx);

// Free bergamot context
void bergamot_free(bergamot_context* ctx);

// Set configuration parameters
void bergamot_set_beam_size(bergamot_context* ctx, int beam_size);
void bergamot_set_normalize(bergamot_context* ctx, bool normalize);
void bergamot_set_max_length_factor(bergamot_context* ctx, int factor);
