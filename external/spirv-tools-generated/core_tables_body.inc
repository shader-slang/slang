// Returns the name of an extension, as an index into kStrings
IndexRange ExtensionToIndexRange(Extension extension) {
  switch(extension) {
    case Extension::kSPV_ALTERA_arbitrary_precision_fixed_point: return IR(0, 43);
    case Extension::kSPV_ALTERA_arbitrary_precision_floating_point: return IR(43, 46);
    case Extension::kSPV_ALTERA_arbitrary_precision_integers: return IR(89, 40);
    case Extension::kSPV_ALTERA_blocking_pipes: return IR(129, 26);
    case Extension::kSPV_ALTERA_fpga_argument_interfaces: return IR(155, 36);
    case Extension::kSPV_ALTERA_fpga_buffer_location: return IR(191, 32);
    case Extension::kSPV_ALTERA_fpga_cluster_attributes: return IR(223, 35);
    case Extension::kSPV_ALTERA_fpga_dsp_control: return IR(258, 28);
    case Extension::kSPV_ALTERA_fpga_invocation_pipelining_attributes: return IR(286, 49);
    case Extension::kSPV_ALTERA_fpga_latency_control: return IR(335, 32);
    case Extension::kSPV_ALTERA_fpga_loop_controls: return IR(367, 30);
    case Extension::kSPV_ALTERA_fpga_memory_accesses: return IR(397, 32);
    case Extension::kSPV_ALTERA_fpga_memory_attributes: return IR(429, 34);
    case Extension::kSPV_ALTERA_fpga_reg: return IR(463, 20);
    case Extension::kSPV_ALTERA_global_variable_fpga_decorations: return IR(483, 44);
    case Extension::kSPV_ALTERA_io_pipes: return IR(527, 20);
    case Extension::kSPV_ALTERA_loop_fuse: return IR(547, 21);
    case Extension::kSPV_ALTERA_runtime_aligned: return IR(568, 27);
    case Extension::kSPV_ALTERA_task_sequence: return IR(595, 25);
    case Extension::kSPV_ALTERA_usm_storage_classes: return IR(620, 31);
    case Extension::kSPV_AMDX_multi_level_acceleration_structure: return IR(651, 44);
    case Extension::kSPV_AMDX_shader_enqueue: return IR(695, 24);
    case Extension::kSPV_AMD_gcn_shader: return IR(719, 19);
    case Extension::kSPV_AMD_gpu_shader_half_float: return IR(738, 30);
    case Extension::kSPV_AMD_gpu_shader_half_float_fetch: return IR(768, 36);
    case Extension::kSPV_AMD_gpu_shader_int16: return IR(804, 25);
    case Extension::kSPV_AMD_shader_ballot: return IR(829, 22);
    case Extension::kSPV_AMD_shader_early_and_late_fragment_tests: return IR(851, 45);
    case Extension::kSPV_AMD_shader_explicit_vertex_parameter: return IR(896, 41);
    case Extension::kSPV_AMD_shader_fragment_mask: return IR(937, 29);
    case Extension::kSPV_AMD_shader_image_load_store_lod: return IR(966, 36);
    case Extension::kSPV_AMD_shader_trinary_minmax: return IR(1002, 30);
    case Extension::kSPV_AMD_texture_gather_bias_lod: return IR(1032, 32);
    case Extension::kSPV_AMD_weak_linkage: return IR(1064, 21);
    case Extension::kSPV_ARM_cooperative_matrix_layouts: return IR(1085, 35);
    case Extension::kSPV_ARM_core_builtins: return IR(1120, 22);
    case Extension::kSPV_ARM_graph: return IR(1142, 14);
    case Extension::kSPV_ARM_tensors: return IR(1156, 16);
    case Extension::kSPV_EXT_arithmetic_fence: return IR(1172, 25);
    case Extension::kSPV_EXT_bfloat16_arithmetic: return IR(1197, 28);
    case Extension::kSPV_EXT_cooperative_matrix_maintenance1: return IR(1225, 40);
    case Extension::kSPV_EXT_cooperative_vector: return IR(1265, 27);
    case Extension::kSPV_EXT_demote_to_helper_invocation: return IR(1292, 36);
    case Extension::kSPV_EXT_descriptor_heap: return IR(1328, 24);
    case Extension::kSPV_EXT_descriptor_indexing: return IR(1352, 28);
    case Extension::kSPV_EXT_float8: return IR(1380, 15);
    case Extension::kSPV_EXT_fragment_fully_covered: return IR(1395, 31);
    case Extension::kSPV_EXT_fragment_invocation_density: return IR(1426, 36);
    case Extension::kSPV_EXT_fragment_shader_interlock: return IR(1462, 34);
    case Extension::kSPV_EXT_long_vector: return IR(1496, 20);
    case Extension::kSPV_EXT_mesh_shader: return IR(1516, 20);
    case Extension::kSPV_EXT_ocp_microscaling_types: return IR(1536, 31);
    case Extension::kSPV_EXT_opacity_micromap: return IR(1567, 25);
    case Extension::kSPV_EXT_optnone: return IR(1592, 16);
    case Extension::kSPV_EXT_physical_storage_buffer: return IR(1608, 32);
    case Extension::kSPV_EXT_relaxed_printf_string_address_space: return IR(1640, 44);
    case Extension::kSPV_EXT_replicated_composites: return IR(1684, 30);
    case Extension::kSPV_EXT_shader_64bit_indexing: return IR(1714, 30);
    case Extension::kSPV_EXT_shader_atomic_float16_add: return IR(1744, 34);
    case Extension::kSPV_EXT_shader_atomic_float_add: return IR(1778, 32);
    case Extension::kSPV_EXT_shader_atomic_float_min_max: return IR(1810, 36);
    case Extension::kSPV_EXT_shader_image_int64: return IR(1846, 27);
    case Extension::kSPV_EXT_shader_invocation_reorder: return IR(1873, 34);
    case Extension::kSPV_EXT_shader_stencil_export: return IR(1907, 30);
    case Extension::kSPV_EXT_shader_subgroup_partitioned: return IR(1937, 36);
    case Extension::kSPV_EXT_shader_tile_image: return IR(1973, 26);
    case Extension::kSPV_EXT_shader_viewport_index_layer: return IR(1999, 36);
    case Extension::kSPV_EXT_split_barrier: return IR(2035, 22);
    case Extension::kSPV_GOOGLE_decorate_string: return IR(2057, 27);
    case Extension::kSPV_GOOGLE_hlsl_functionality1: return IR(2084, 31);
    case Extension::kSPV_GOOGLE_user_type: return IR(2115, 21);
    case Extension::kSPV_INTEL_16bit_atomics: return IR(2136, 24);
    case Extension::kSPV_INTEL_2d_block_io: return IR(2160, 22);
    case Extension::kSPV_INTEL_arbitrary_precision_fixed_point: return IR(2182, 42);
    case Extension::kSPV_INTEL_arbitrary_precision_floating_point: return IR(2224, 45);
    case Extension::kSPV_INTEL_arbitrary_precision_integers: return IR(2269, 39);
    case Extension::kSPV_INTEL_bfloat16_conversion: return IR(2308, 30);
    case Extension::kSPV_INTEL_bindless_images: return IR(2338, 26);
    case Extension::kSPV_INTEL_blocking_pipes: return IR(2364, 25);
    case Extension::kSPV_INTEL_cache_controls: return IR(2389, 25);
    case Extension::kSPV_INTEL_debug_module: return IR(2414, 23);
    case Extension::kSPV_INTEL_device_barrier: return IR(2437, 25);
    case Extension::kSPV_INTEL_device_side_avc_motion_estimation: return IR(2462, 44);
    case Extension::kSPV_INTEL_float_controls2: return IR(2506, 26);
    case Extension::kSPV_INTEL_fp_conversions: return IR(2532, 25);
    case Extension::kSPV_INTEL_fp_fast_math_mode: return IR(2557, 28);
    case Extension::kSPV_INTEL_fp_max_error: return IR(2585, 23);
    case Extension::kSPV_INTEL_fpga_argument_interfaces: return IR(2608, 35);
    case Extension::kSPV_INTEL_fpga_buffer_location: return IR(2643, 31);
    case Extension::kSPV_INTEL_fpga_cluster_attributes: return IR(2674, 34);
    case Extension::kSPV_INTEL_fpga_dsp_control: return IR(2708, 27);
    case Extension::kSPV_INTEL_fpga_invocation_pipelining_attributes: return IR(2735, 48);
    case Extension::kSPV_INTEL_fpga_latency_control: return IR(2783, 31);
    case Extension::kSPV_INTEL_fpga_loop_controls: return IR(2814, 29);
    case Extension::kSPV_INTEL_fpga_memory_accesses: return IR(2843, 31);
    case Extension::kSPV_INTEL_fpga_memory_attributes: return IR(2874, 33);
    case Extension::kSPV_INTEL_fpga_reg: return IR(2907, 19);
    case Extension::kSPV_INTEL_function_pointers: return IR(2926, 28);
    case Extension::kSPV_INTEL_function_variants: return IR(2954, 28);
    case Extension::kSPV_INTEL_global_variable_fpga_decorations: return IR(2982, 43);
    case Extension::kSPV_INTEL_global_variable_host_access: return IR(3025, 38);
    case Extension::kSPV_INTEL_inline_assembly: return IR(3063, 26);
    case Extension::kSPV_INTEL_int4: return IR(3089, 15);
    case Extension::kSPV_INTEL_io_pipes: return IR(3104, 19);
    case Extension::kSPV_INTEL_kernel_attributes: return IR(3123, 28);
    case Extension::kSPV_INTEL_long_composites: return IR(3151, 26);
    case Extension::kSPV_INTEL_loop_fuse: return IR(3177, 20);
    case Extension::kSPV_INTEL_masked_gather_scatter: return IR(3197, 32);
    case Extension::kSPV_INTEL_maximum_registers: return IR(3229, 28);
    case Extension::kSPV_INTEL_media_block_io: return IR(3257, 25);
    case Extension::kSPV_INTEL_memory_access_aliasing: return IR(3282, 33);
    case Extension::kSPV_INTEL_optnone: return IR(3315, 18);
    case Extension::kSPV_INTEL_pause: return IR(3333, 16);
    case Extension::kSPV_INTEL_predicated_io: return IR(3349, 24);
    case Extension::kSPV_INTEL_rounded_divide_sqrt: return IR(3373, 30);
    case Extension::kSPV_INTEL_runtime_aligned: return IR(3403, 26);
    case Extension::kSPV_INTEL_shader_integer_functions2: return IR(3429, 36);
    case Extension::kSPV_INTEL_split_barrier: return IR(3465, 24);
    case Extension::kSPV_INTEL_subgroup_bitcast_shuffle: return IR(3489, 35);
    case Extension::kSPV_INTEL_subgroup_buffer_prefetch: return IR(3524, 35);
    case Extension::kSPV_INTEL_subgroup_matrix_multiply_accumulate: return IR(3559, 46);
    case Extension::kSPV_INTEL_subgroup_matrix_multiply_accumulate_float4: return IR(3605, 53);
    case Extension::kSPV_INTEL_subgroup_matrix_multiply_accumulate_float8: return IR(3658, 53);
    case Extension::kSPV_INTEL_subgroups: return IR(3711, 20);
    case Extension::kSPV_INTEL_task_sequence: return IR(3731, 24);
    case Extension::kSPV_INTEL_tensor_float32_conversion: return IR(3755, 36);
    case Extension::kSPV_INTEL_ternary_bitwise_function: return IR(3791, 35);
    case Extension::kSPV_INTEL_unstructured_loop_controls: return IR(3826, 37);
    case Extension::kSPV_INTEL_usm_storage_classes: return IR(3863, 30);
    case Extension::kSPV_INTEL_variable_length_array: return IR(3893, 32);
    case Extension::kSPV_INTEL_vector_compute: return IR(3925, 25);
    case Extension::kSPV_KHR_16bit_storage: return IR(3950, 22);
    case Extension::kSPV_KHR_8bit_storage: return IR(3972, 21);
    case Extension::kSPV_KHR_abort: return IR(3993, 14);
    case Extension::kSPV_KHR_bfloat16: return IR(4007, 17);
    case Extension::kSPV_KHR_bit_instructions: return IR(4024, 25);
    case Extension::kSPV_KHR_compute_shader_derivatives: return IR(4049, 35);
    case Extension::kSPV_KHR_constant_data: return IR(4084, 22);
    case Extension::kSPV_KHR_cooperative_matrix: return IR(4106, 27);
    case Extension::kSPV_KHR_device_group: return IR(4133, 21);
    case Extension::kSPV_KHR_expect_assume: return IR(4154, 22);
    case Extension::kSPV_KHR_float_controls: return IR(4176, 23);
    case Extension::kSPV_KHR_float_controls2: return IR(4199, 24);
    case Extension::kSPV_KHR_fma: return IR(4223, 12);
    case Extension::kSPV_KHR_fragment_shader_barycentric: return IR(4235, 36);
    case Extension::kSPV_KHR_fragment_shading_rate: return IR(4271, 30);
    case Extension::kSPV_KHR_integer_dot_product: return IR(4301, 28);
    case Extension::kSPV_KHR_linkonce_odr: return IR(4329, 21);
    case Extension::kSPV_KHR_maximal_reconvergence: return IR(4350, 30);
    case Extension::kSPV_KHR_multiview: return IR(4380, 18);
    case Extension::kSPV_KHR_no_integer_wrap_decoration: return IR(4398, 35);
    case Extension::kSPV_KHR_non_semantic_info: return IR(4433, 26);
    case Extension::kSPV_KHR_opacity_micromap: return IR(4459, 25);
    case Extension::kSPV_KHR_physical_storage_buffer: return IR(4484, 32);
    case Extension::kSPV_KHR_poison_freeze: return IR(4516, 22);
    case Extension::kSPV_KHR_post_depth_coverage: return IR(4538, 28);
    case Extension::kSPV_KHR_quad_control: return IR(4566, 21);
    case Extension::kSPV_KHR_ray_cull_mask: return IR(4587, 22);
    case Extension::kSPV_KHR_ray_query: return IR(4609, 18);
    case Extension::kSPV_KHR_ray_tracing: return IR(4627, 20);
    case Extension::kSPV_KHR_ray_tracing_position_fetch: return IR(4647, 35);
    case Extension::kSPV_KHR_relaxed_extended_instruction: return IR(4682, 37);
    case Extension::kSPV_KHR_shader_atomic_counter_ops: return IR(4719, 34);
    case Extension::kSPV_KHR_shader_ballot: return IR(4753, 22);
    case Extension::kSPV_KHR_shader_clock: return IR(4775, 21);
    case Extension::kSPV_KHR_shader_draw_parameters: return IR(4796, 31);
    case Extension::kSPV_KHR_storage_buffer_storage_class: return IR(4827, 37);
    case Extension::kSPV_KHR_subgroup_rotate: return IR(4864, 24);
    case Extension::kSPV_KHR_subgroup_uniform_control_flow: return IR(4888, 38);
    case Extension::kSPV_KHR_subgroup_vote: return IR(4926, 22);
    case Extension::kSPV_KHR_terminate_invocation: return IR(4948, 29);
    case Extension::kSPV_KHR_uniform_group_instructions: return IR(4977, 35);
    case Extension::kSPV_KHR_untyped_pointers: return IR(5012, 25);
    case Extension::kSPV_KHR_variable_pointers: return IR(5037, 26);
    case Extension::kSPV_KHR_vulkan_memory_model: return IR(5063, 28);
    case Extension::kSPV_KHR_workgroup_memory_explicit_layout: return IR(5091, 41);
    case Extension::kSPV_NVX_multiview_per_view_attributes: return IR(5132, 38);
    case Extension::kSPV_NV_bindless_texture: return IR(5170, 24);
    case Extension::kSPV_NV_cluster_acceleration_structure: return IR(5194, 38);
    case Extension::kSPV_NV_compute_shader_derivatives: return IR(5232, 34);
    case Extension::kSPV_NV_cooperative_matrix: return IR(5266, 26);
    case Extension::kSPV_NV_cooperative_matrix2: return IR(5292, 27);
    case Extension::kSPV_NV_cooperative_matrix_decode_vector: return IR(5319, 40);
    case Extension::kSPV_NV_cooperative_vector: return IR(5359, 26);
    case Extension::kSPV_NV_displacement_micromap: return IR(5385, 29);
    case Extension::kSPV_NV_fragment_shader_barycentric: return IR(5414, 35);
    case Extension::kSPV_NV_geometry_shader_passthrough: return IR(5449, 35);
    case Extension::kSPV_NV_linear_swept_spheres: return IR(5484, 28);
    case Extension::kSPV_NV_mesh_shader: return IR(5512, 19);
    case Extension::kSPV_NV_push_constant_bank: return IR(5531, 26);
    case Extension::kSPV_NV_raw_access_chains: return IR(5557, 25);
    case Extension::kSPV_NV_ray_tracing: return IR(5582, 19);
    case Extension::kSPV_NV_ray_tracing_motion_blur: return IR(5601, 31);
    case Extension::kSPV_NV_sample_mask_override_coverage: return IR(5632, 37);
    case Extension::kSPV_NV_shader_atomic_fp16_vector: return IR(5669, 33);
    case Extension::kSPV_NV_shader_image_footprint: return IR(5702, 30);
    case Extension::kSPV_NV_shader_invocation_reorder: return IR(5732, 33);
    case Extension::kSPV_NV_shader_sm_builtins: return IR(5765, 26);
    case Extension::kSPV_NV_shader_subgroup_partitioned: return IR(5791, 35);
    case Extension::kSPV_NV_shading_rate: return IR(5826, 20);
    case Extension::kSPV_NV_stereo_view_rendering: return IR(5846, 29);
    case Extension::kSPV_NV_tensor_addressing: return IR(5875, 25);
    case Extension::kSPV_NV_viewport_array2: return IR(5900, 23);
    case Extension::kSPV_QCOM_bfloat16_muladd: return IR(5923, 25);
    case Extension::kSPV_QCOM_cooperative_matrix_conversion: return IR(5948, 39);
    case Extension::kSPV_QCOM_image_processing: return IR(5987, 26);
    case Extension::kSPV_QCOM_image_processing2: return IR(6013, 27);
    case Extension::kSPV_QCOM_image_processing3: return IR(6040, 27);
    case Extension::kSPV_QCOM_image_vector_read_write: return IR(6067, 33);
    case Extension::kSPV_QCOM_multiple_wait_queues: return IR(6100, 30);
    case Extension::kSPV_QCOM_subgroup_size: return IR(6130, 23);
    case Extension::kSPV_QCOM_tile_shading: return IR(6153, 22);
    case Extension::kSPV_SAMSUNG_intrinsic: return IR(6175, 22);
    case Extension::kSPV_VALIDATOR_ignore_type_decl_unique: return IR(6197, 38);
    case Extension::kSPV_VALVE_mixed_float_dot_product: return IR(6235, 34);
    default: break;
  }
  return {};
}

// Extension names and values, ordered by name
// The fields in order are:
//   name, indexing into kStrings
//   enum value
static const std::array<NameValue,215> kExtensionNames{{
    {IR(0, 43), static_cast<uint32_t>(kSPV_ALTERA_arbitrary_precision_fixed_point)},
    {IR(43, 46), static_cast<uint32_t>(kSPV_ALTERA_arbitrary_precision_floating_point)},
    {IR(89, 40), static_cast<uint32_t>(kSPV_ALTERA_arbitrary_precision_integers)},
    {IR(129, 26), static_cast<uint32_t>(kSPV_ALTERA_blocking_pipes)},
    {IR(155, 36), static_cast<uint32_t>(kSPV_ALTERA_fpga_argument_interfaces)},
    {IR(191, 32), static_cast<uint32_t>(kSPV_ALTERA_fpga_buffer_location)},
    {IR(223, 35), static_cast<uint32_t>(kSPV_ALTERA_fpga_cluster_attributes)},
    {IR(258, 28), static_cast<uint32_t>(kSPV_ALTERA_fpga_dsp_control)},
    {IR(286, 49), static_cast<uint32_t>(kSPV_ALTERA_fpga_invocation_pipelining_attributes)},
    {IR(335, 32), static_cast<uint32_t>(kSPV_ALTERA_fpga_latency_control)},
    {IR(367, 30), static_cast<uint32_t>(kSPV_ALTERA_fpga_loop_controls)},
    {IR(397, 32), static_cast<uint32_t>(kSPV_ALTERA_fpga_memory_accesses)},
    {IR(429, 34), static_cast<uint32_t>(kSPV_ALTERA_fpga_memory_attributes)},
    {IR(463, 20), static_cast<uint32_t>(kSPV_ALTERA_fpga_reg)},
    {IR(483, 44), static_cast<uint32_t>(kSPV_ALTERA_global_variable_fpga_decorations)},
    {IR(527, 20), static_cast<uint32_t>(kSPV_ALTERA_io_pipes)},
    {IR(547, 21), static_cast<uint32_t>(kSPV_ALTERA_loop_fuse)},
    {IR(568, 27), static_cast<uint32_t>(kSPV_ALTERA_runtime_aligned)},
    {IR(595, 25), static_cast<uint32_t>(kSPV_ALTERA_task_sequence)},
    {IR(620, 31), static_cast<uint32_t>(kSPV_ALTERA_usm_storage_classes)},
    {IR(651, 44), static_cast<uint32_t>(kSPV_AMDX_multi_level_acceleration_structure)},
    {IR(695, 24), static_cast<uint32_t>(kSPV_AMDX_shader_enqueue)},
    {IR(719, 19), static_cast<uint32_t>(kSPV_AMD_gcn_shader)},
    {IR(738, 30), static_cast<uint32_t>(kSPV_AMD_gpu_shader_half_float)},
    {IR(768, 36), static_cast<uint32_t>(kSPV_AMD_gpu_shader_half_float_fetch)},
    {IR(804, 25), static_cast<uint32_t>(kSPV_AMD_gpu_shader_int16)},
    {IR(829, 22), static_cast<uint32_t>(kSPV_AMD_shader_ballot)},
    {IR(851, 45), static_cast<uint32_t>(kSPV_AMD_shader_early_and_late_fragment_tests)},
    {IR(896, 41), static_cast<uint32_t>(kSPV_AMD_shader_explicit_vertex_parameter)},
    {IR(937, 29), static_cast<uint32_t>(kSPV_AMD_shader_fragment_mask)},
    {IR(966, 36), static_cast<uint32_t>(kSPV_AMD_shader_image_load_store_lod)},
    {IR(1002, 30), static_cast<uint32_t>(kSPV_AMD_shader_trinary_minmax)},
    {IR(1032, 32), static_cast<uint32_t>(kSPV_AMD_texture_gather_bias_lod)},
    {IR(1064, 21), static_cast<uint32_t>(kSPV_AMD_weak_linkage)},
    {IR(1085, 35), static_cast<uint32_t>(kSPV_ARM_cooperative_matrix_layouts)},
    {IR(1120, 22), static_cast<uint32_t>(kSPV_ARM_core_builtins)},
    {IR(1142, 14), static_cast<uint32_t>(kSPV_ARM_graph)},
    {IR(1156, 16), static_cast<uint32_t>(kSPV_ARM_tensors)},
    {IR(1172, 25), static_cast<uint32_t>(kSPV_EXT_arithmetic_fence)},
    {IR(1197, 28), static_cast<uint32_t>(kSPV_EXT_bfloat16_arithmetic)},
    {IR(1225, 40), static_cast<uint32_t>(kSPV_EXT_cooperative_matrix_maintenance1)},
    {IR(1265, 27), static_cast<uint32_t>(kSPV_EXT_cooperative_vector)},
    {IR(1292, 36), static_cast<uint32_t>(kSPV_EXT_demote_to_helper_invocation)},
    {IR(1328, 24), static_cast<uint32_t>(kSPV_EXT_descriptor_heap)},
    {IR(1352, 28), static_cast<uint32_t>(kSPV_EXT_descriptor_indexing)},
    {IR(1380, 15), static_cast<uint32_t>(kSPV_EXT_float8)},
    {IR(1395, 31), static_cast<uint32_t>(kSPV_EXT_fragment_fully_covered)},
    {IR(1426, 36), static_cast<uint32_t>(kSPV_EXT_fragment_invocation_density)},
    {IR(1462, 34), static_cast<uint32_t>(kSPV_EXT_fragment_shader_interlock)},
    {IR(1496, 20), static_cast<uint32_t>(kSPV_EXT_long_vector)},
    {IR(1516, 20), static_cast<uint32_t>(kSPV_EXT_mesh_shader)},
    {IR(1536, 31), static_cast<uint32_t>(kSPV_EXT_ocp_microscaling_types)},
    {IR(1567, 25), static_cast<uint32_t>(kSPV_EXT_opacity_micromap)},
    {IR(1592, 16), static_cast<uint32_t>(kSPV_EXT_optnone)},
    {IR(1608, 32), static_cast<uint32_t>(kSPV_EXT_physical_storage_buffer)},
    {IR(1640, 44), static_cast<uint32_t>(kSPV_EXT_relaxed_printf_string_address_space)},
    {IR(1684, 30), static_cast<uint32_t>(kSPV_EXT_replicated_composites)},
    {IR(1714, 30), static_cast<uint32_t>(kSPV_EXT_shader_64bit_indexing)},
    {IR(1744, 34), static_cast<uint32_t>(kSPV_EXT_shader_atomic_float16_add)},
    {IR(1778, 32), static_cast<uint32_t>(kSPV_EXT_shader_atomic_float_add)},
    {IR(1810, 36), static_cast<uint32_t>(kSPV_EXT_shader_atomic_float_min_max)},
    {IR(1846, 27), static_cast<uint32_t>(kSPV_EXT_shader_image_int64)},
    {IR(1873, 34), static_cast<uint32_t>(kSPV_EXT_shader_invocation_reorder)},
    {IR(1907, 30), static_cast<uint32_t>(kSPV_EXT_shader_stencil_export)},
    {IR(1937, 36), static_cast<uint32_t>(kSPV_EXT_shader_subgroup_partitioned)},
    {IR(1973, 26), static_cast<uint32_t>(kSPV_EXT_shader_tile_image)},
    {IR(1999, 36), static_cast<uint32_t>(kSPV_EXT_shader_viewport_index_layer)},
    {IR(2035, 22), static_cast<uint32_t>(kSPV_EXT_split_barrier)},
    {IR(2057, 27), static_cast<uint32_t>(kSPV_GOOGLE_decorate_string)},
    {IR(2084, 31), static_cast<uint32_t>(kSPV_GOOGLE_hlsl_functionality1)},
    {IR(2115, 21), static_cast<uint32_t>(kSPV_GOOGLE_user_type)},
    {IR(2136, 24), static_cast<uint32_t>(kSPV_INTEL_16bit_atomics)},
    {IR(2160, 22), static_cast<uint32_t>(kSPV_INTEL_2d_block_io)},
    {IR(2182, 42), static_cast<uint32_t>(kSPV_INTEL_arbitrary_precision_fixed_point)},
    {IR(2224, 45), static_cast<uint32_t>(kSPV_INTEL_arbitrary_precision_floating_point)},
    {IR(2269, 39), static_cast<uint32_t>(kSPV_INTEL_arbitrary_precision_integers)},
    {IR(2308, 30), static_cast<uint32_t>(kSPV_INTEL_bfloat16_conversion)},
    {IR(2338, 26), static_cast<uint32_t>(kSPV_INTEL_bindless_images)},
    {IR(2364, 25), static_cast<uint32_t>(kSPV_INTEL_blocking_pipes)},
    {IR(2389, 25), static_cast<uint32_t>(kSPV_INTEL_cache_controls)},
    {IR(2414, 23), static_cast<uint32_t>(kSPV_INTEL_debug_module)},
    {IR(2437, 25), static_cast<uint32_t>(kSPV_INTEL_device_barrier)},
    {IR(2462, 44), static_cast<uint32_t>(kSPV_INTEL_device_side_avc_motion_estimation)},
    {IR(2506, 26), static_cast<uint32_t>(kSPV_INTEL_float_controls2)},
    {IR(2532, 25), static_cast<uint32_t>(kSPV_INTEL_fp_conversions)},
    {IR(2557, 28), static_cast<uint32_t>(kSPV_INTEL_fp_fast_math_mode)},
    {IR(2585, 23), static_cast<uint32_t>(kSPV_INTEL_fp_max_error)},
    {IR(2608, 35), static_cast<uint32_t>(kSPV_INTEL_fpga_argument_interfaces)},
    {IR(2643, 31), static_cast<uint32_t>(kSPV_INTEL_fpga_buffer_location)},
    {IR(2674, 34), static_cast<uint32_t>(kSPV_INTEL_fpga_cluster_attributes)},
    {IR(2708, 27), static_cast<uint32_t>(kSPV_INTEL_fpga_dsp_control)},
    {IR(2735, 48), static_cast<uint32_t>(kSPV_INTEL_fpga_invocation_pipelining_attributes)},
    {IR(2783, 31), static_cast<uint32_t>(kSPV_INTEL_fpga_latency_control)},
    {IR(2814, 29), static_cast<uint32_t>(kSPV_INTEL_fpga_loop_controls)},
    {IR(2843, 31), static_cast<uint32_t>(kSPV_INTEL_fpga_memory_accesses)},
    {IR(2874, 33), static_cast<uint32_t>(kSPV_INTEL_fpga_memory_attributes)},
    {IR(2907, 19), static_cast<uint32_t>(kSPV_INTEL_fpga_reg)},
    {IR(2926, 28), static_cast<uint32_t>(kSPV_INTEL_function_pointers)},
    {IR(2954, 28), static_cast<uint32_t>(kSPV_INTEL_function_variants)},
    {IR(2982, 43), static_cast<uint32_t>(kSPV_INTEL_global_variable_fpga_decorations)},
    {IR(3025, 38), static_cast<uint32_t>(kSPV_INTEL_global_variable_host_access)},
    {IR(3063, 26), static_cast<uint32_t>(kSPV_INTEL_inline_assembly)},
    {IR(3089, 15), static_cast<uint32_t>(kSPV_INTEL_int4)},
    {IR(3104, 19), static_cast<uint32_t>(kSPV_INTEL_io_pipes)},
    {IR(3123, 28), static_cast<uint32_t>(kSPV_INTEL_kernel_attributes)},
    {IR(3151, 26), static_cast<uint32_t>(kSPV_INTEL_long_composites)},
    {IR(3177, 20), static_cast<uint32_t>(kSPV_INTEL_loop_fuse)},
    {IR(3197, 32), static_cast<uint32_t>(kSPV_INTEL_masked_gather_scatter)},
    {IR(3229, 28), static_cast<uint32_t>(kSPV_INTEL_maximum_registers)},
    {IR(3257, 25), static_cast<uint32_t>(kSPV_INTEL_media_block_io)},
    {IR(3282, 33), static_cast<uint32_t>(kSPV_INTEL_memory_access_aliasing)},
    {IR(3315, 18), static_cast<uint32_t>(kSPV_INTEL_optnone)},
    {IR(3333, 16), static_cast<uint32_t>(kSPV_INTEL_pause)},
    {IR(3349, 24), static_cast<uint32_t>(kSPV_INTEL_predicated_io)},
    {IR(3373, 30), static_cast<uint32_t>(kSPV_INTEL_rounded_divide_sqrt)},
    {IR(3403, 26), static_cast<uint32_t>(kSPV_INTEL_runtime_aligned)},
    {IR(3429, 36), static_cast<uint32_t>(kSPV_INTEL_shader_integer_functions2)},
    {IR(3465, 24), static_cast<uint32_t>(kSPV_INTEL_split_barrier)},
    {IR(3489, 35), static_cast<uint32_t>(kSPV_INTEL_subgroup_bitcast_shuffle)},
    {IR(3524, 35), static_cast<uint32_t>(kSPV_INTEL_subgroup_buffer_prefetch)},
    {IR(3559, 46), static_cast<uint32_t>(kSPV_INTEL_subgroup_matrix_multiply_accumulate)},
    {IR(3605, 53), static_cast<uint32_t>(kSPV_INTEL_subgroup_matrix_multiply_accumulate_float4)},
    {IR(3658, 53), static_cast<uint32_t>(kSPV_INTEL_subgroup_matrix_multiply_accumulate_float8)},
    {IR(3711, 20), static_cast<uint32_t>(kSPV_INTEL_subgroups)},
    {IR(3731, 24), static_cast<uint32_t>(kSPV_INTEL_task_sequence)},
    {IR(3755, 36), static_cast<uint32_t>(kSPV_INTEL_tensor_float32_conversion)},
    {IR(3791, 35), static_cast<uint32_t>(kSPV_INTEL_ternary_bitwise_function)},
    {IR(3826, 37), static_cast<uint32_t>(kSPV_INTEL_unstructured_loop_controls)},
    {IR(3863, 30), static_cast<uint32_t>(kSPV_INTEL_usm_storage_classes)},
    {IR(3893, 32), static_cast<uint32_t>(kSPV_INTEL_variable_length_array)},
    {IR(3925, 25), static_cast<uint32_t>(kSPV_INTEL_vector_compute)},
    {IR(3950, 22), static_cast<uint32_t>(kSPV_KHR_16bit_storage)},
    {IR(3972, 21), static_cast<uint32_t>(kSPV_KHR_8bit_storage)},
    {IR(3993, 14), static_cast<uint32_t>(kSPV_KHR_abort)},
    {IR(4007, 17), static_cast<uint32_t>(kSPV_KHR_bfloat16)},
    {IR(4024, 25), static_cast<uint32_t>(kSPV_KHR_bit_instructions)},
    {IR(4049, 35), static_cast<uint32_t>(kSPV_KHR_compute_shader_derivatives)},
    {IR(4084, 22), static_cast<uint32_t>(kSPV_KHR_constant_data)},
    {IR(4106, 27), static_cast<uint32_t>(kSPV_KHR_cooperative_matrix)},
    {IR(4133, 21), static_cast<uint32_t>(kSPV_KHR_device_group)},
    {IR(4154, 22), static_cast<uint32_t>(kSPV_KHR_expect_assume)},
    {IR(4176, 23), static_cast<uint32_t>(kSPV_KHR_float_controls)},
    {IR(4199, 24), static_cast<uint32_t>(kSPV_KHR_float_controls2)},
    {IR(4223, 12), static_cast<uint32_t>(kSPV_KHR_fma)},
    {IR(4235, 36), static_cast<uint32_t>(kSPV_KHR_fragment_shader_barycentric)},
    {IR(4271, 30), static_cast<uint32_t>(kSPV_KHR_fragment_shading_rate)},
    {IR(4301, 28), static_cast<uint32_t>(kSPV_KHR_integer_dot_product)},
    {IR(4329, 21), static_cast<uint32_t>(kSPV_KHR_linkonce_odr)},
    {IR(4350, 30), static_cast<uint32_t>(kSPV_KHR_maximal_reconvergence)},
    {IR(4380, 18), static_cast<uint32_t>(kSPV_KHR_multiview)},
    {IR(4398, 35), static_cast<uint32_t>(kSPV_KHR_no_integer_wrap_decoration)},
    {IR(4433, 26), static_cast<uint32_t>(kSPV_KHR_non_semantic_info)},
    {IR(4459, 25), static_cast<uint32_t>(kSPV_KHR_opacity_micromap)},
    {IR(4484, 32), static_cast<uint32_t>(kSPV_KHR_physical_storage_buffer)},
    {IR(4516, 22), static_cast<uint32_t>(kSPV_KHR_poison_freeze)},
    {IR(4538, 28), static_cast<uint32_t>(kSPV_KHR_post_depth_coverage)},
    {IR(4566, 21), static_cast<uint32_t>(kSPV_KHR_quad_control)},
    {IR(4587, 22), static_cast<uint32_t>(kSPV_KHR_ray_cull_mask)},
    {IR(4609, 18), static_cast<uint32_t>(kSPV_KHR_ray_query)},
    {IR(4627, 20), static_cast<uint32_t>(kSPV_KHR_ray_tracing)},
    {IR(4647, 35), static_cast<uint32_t>(kSPV_KHR_ray_tracing_position_fetch)},
    {IR(4682, 37), static_cast<uint32_t>(kSPV_KHR_relaxed_extended_instruction)},
    {IR(4719, 34), static_cast<uint32_t>(kSPV_KHR_shader_atomic_counter_ops)},
    {IR(4753, 22), static_cast<uint32_t>(kSPV_KHR_shader_ballot)},
    {IR(4775, 21), static_cast<uint32_t>(kSPV_KHR_shader_clock)},
    {IR(4796, 31), static_cast<uint32_t>(kSPV_KHR_shader_draw_parameters)},
    {IR(4827, 37), static_cast<uint32_t>(kSPV_KHR_storage_buffer_storage_class)},
    {IR(4864, 24), static_cast<uint32_t>(kSPV_KHR_subgroup_rotate)},
    {IR(4888, 38), static_cast<uint32_t>(kSPV_KHR_subgroup_uniform_control_flow)},
    {IR(4926, 22), static_cast<uint32_t>(kSPV_KHR_subgroup_vote)},
    {IR(4948, 29), static_cast<uint32_t>(kSPV_KHR_terminate_invocation)},
    {IR(4977, 35), static_cast<uint32_t>(kSPV_KHR_uniform_group_instructions)},
    {IR(5012, 25), static_cast<uint32_t>(kSPV_KHR_untyped_pointers)},
    {IR(5037, 26), static_cast<uint32_t>(kSPV_KHR_variable_pointers)},
    {IR(5063, 28), static_cast<uint32_t>(kSPV_KHR_vulkan_memory_model)},
    {IR(5091, 41), static_cast<uint32_t>(kSPV_KHR_workgroup_memory_explicit_layout)},
    {IR(5132, 38), static_cast<uint32_t>(kSPV_NVX_multiview_per_view_attributes)},
    {IR(5170, 24), static_cast<uint32_t>(kSPV_NV_bindless_texture)},
    {IR(5194, 38), static_cast<uint32_t>(kSPV_NV_cluster_acceleration_structure)},
    {IR(5232, 34), static_cast<uint32_t>(kSPV_NV_compute_shader_derivatives)},
    {IR(5266, 26), static_cast<uint32_t>(kSPV_NV_cooperative_matrix)},
    {IR(5292, 27), static_cast<uint32_t>(kSPV_NV_cooperative_matrix2)},
    {IR(5319, 40), static_cast<uint32_t>(kSPV_NV_cooperative_matrix_decode_vector)},
    {IR(5359, 26), static_cast<uint32_t>(kSPV_NV_cooperative_vector)},
    {IR(5385, 29), static_cast<uint32_t>(kSPV_NV_displacement_micromap)},
    {IR(5414, 35), static_cast<uint32_t>(kSPV_NV_fragment_shader_barycentric)},
    {IR(5449, 35), static_cast<uint32_t>(kSPV_NV_geometry_shader_passthrough)},
    {IR(5484, 28), static_cast<uint32_t>(kSPV_NV_linear_swept_spheres)},
    {IR(5512, 19), static_cast<uint32_t>(kSPV_NV_mesh_shader)},
    {IR(5531, 26), static_cast<uint32_t>(kSPV_NV_push_constant_bank)},
    {IR(5557, 25), static_cast<uint32_t>(kSPV_NV_raw_access_chains)},
    {IR(5582, 19), static_cast<uint32_t>(kSPV_NV_ray_tracing)},
    {IR(5601, 31), static_cast<uint32_t>(kSPV_NV_ray_tracing_motion_blur)},
    {IR(5632, 37), static_cast<uint32_t>(kSPV_NV_sample_mask_override_coverage)},
    {IR(5669, 33), static_cast<uint32_t>(kSPV_NV_shader_atomic_fp16_vector)},
    {IR(5702, 30), static_cast<uint32_t>(kSPV_NV_shader_image_footprint)},
    {IR(5732, 33), static_cast<uint32_t>(kSPV_NV_shader_invocation_reorder)},
    {IR(5765, 26), static_cast<uint32_t>(kSPV_NV_shader_sm_builtins)},
    {IR(5791, 35), static_cast<uint32_t>(kSPV_NV_shader_subgroup_partitioned)},
    {IR(5826, 20), static_cast<uint32_t>(kSPV_NV_shading_rate)},
    {IR(5846, 29), static_cast<uint32_t>(kSPV_NV_stereo_view_rendering)},
    {IR(5875, 25), static_cast<uint32_t>(kSPV_NV_tensor_addressing)},
    {IR(5900, 23), static_cast<uint32_t>(kSPV_NV_viewport_array2)},
    {IR(5923, 25), static_cast<uint32_t>(kSPV_QCOM_bfloat16_muladd)},
    {IR(5948, 39), static_cast<uint32_t>(kSPV_QCOM_cooperative_matrix_conversion)},
    {IR(5987, 26), static_cast<uint32_t>(kSPV_QCOM_image_processing)},
    {IR(6013, 27), static_cast<uint32_t>(kSPV_QCOM_image_processing2)},
    {IR(6040, 27), static_cast<uint32_t>(kSPV_QCOM_image_processing3)},
    {IR(6067, 33), static_cast<uint32_t>(kSPV_QCOM_image_vector_read_write)},
    {IR(6100, 30), static_cast<uint32_t>(kSPV_QCOM_multiple_wait_queues)},
    {IR(6130, 23), static_cast<uint32_t>(kSPV_QCOM_subgroup_size)},
    {IR(6153, 22), static_cast<uint32_t>(kSPV_QCOM_tile_shading)},
    {IR(6175, 22), static_cast<uint32_t>(kSPV_SAMSUNG_intrinsic)},
    {IR(6197, 38), static_cast<uint32_t>(kSPV_VALIDATOR_ignore_type_decl_unique)},
    {IR(6235, 34), static_cast<uint32_t>(kSPV_VALVE_mixed_float_dot_product)},
}};

// Operand descriptions, ordered by (operand kind, operand enum value).
// The fields in order are:
//   enum value
//   operands, an IndexRange into kOperandSpans
//   name, a character-counting IndexRange into kStrings
//   aliases, an IndexRange into kAliasSpans
//   capabilities, an IndexRange into kCapabilitySpans
//   extensions, as an IndexRange into kExtensionSpans
//   version, first version of SPIR-V that has it
//   lastVersion, last version of SPIR-V that has it
static const std::array<OperandDesc, 1306> kOperandsByValue{{
  {0,IR(0, 0),IR(6269, 9)/* ReadOnly */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {1,IR(0, 0),IR(6285, 10)/* WriteOnly */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {2,IR(0, 0),IR(6295, 10)/* ReadWrite */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {0,IR(0, 0),IR(6305, 19)/* AccessShape2x1QCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_ACCESS_SHAPE
  {1,IR(0, 0),IR(6324, 19)/* AccessShape3x1QCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_ACCESS_SHAPE
  {2,IR(0, 0),IR(6343, 19)/* AccessShape4x1QCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_ACCESS_SHAPE
  {3,IR(0, 0),IR(6362, 19)/* AccessShape2x2QCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_ACCESS_SHAPE
  {0,IR(0, 0),IR(6381, 8)/* Logical */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {1,IR(0, 0),IR(6389, 11)/* Physical32 */,IR(0, 0),IR(1, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {2,IR(0, 0),IR(6410, 11)/* Physical64 */,IR(0, 0),IR(1, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {5348,IR(0, 0),IR(6421, 24)/* PhysicalStorageBuffer64 */,IR(0, 1),IR(2, 1),IR(0, 2),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {0,IR(0, 0),IR(6503, 9)/* Position */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {1,IR(0, 0),IR(6519, 10)/* PointSize */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {3,IR(0, 0),IR(6529, 13)/* ClipDistance */,IR(0, 0),IR(4, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4,IR(0, 0),IR(6542, 13)/* CullDistance */,IR(0, 0),IR(5, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5,IR(0, 0),IR(6555, 9)/* VertexId */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {6,IR(0, 0),IR(6564, 11)/* InstanceId */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {7,IR(0, 0),IR(6575, 12)/* PrimitiveId */,IR(0, 0),IR(6, 6),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {8,IR(0, 0),IR(6665, 13)/* InvocationId */,IR(0, 0),IR(12, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {9,IR(0, 0),IR(6678, 6)/* Layer */,IR(0, 0),IR(14, 5),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {10,IR(0, 0),IR(6724, 14)/* ViewportIndex */,IR(0, 0),IR(19, 5),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {11,IR(0, 0),IR(6772, 15)/* TessLevelOuter */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {12,IR(0, 0),IR(6787, 15)/* TessLevelInner */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {13,IR(0, 0),IR(6802, 10)/* TessCoord */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {14,IR(0, 0),IR(6812, 14)/* PatchVertices */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {15,IR(0, 0),IR(6826, 10)/* FragCoord */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {16,IR(0, 0),IR(6836, 11)/* PointCoord */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {17,IR(0, 0),IR(6847, 12)/* FrontFacing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {18,IR(0, 0),IR(6859, 9)/* SampleId */,IR(0, 0),IR(25, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {19,IR(0, 0),IR(6886, 15)/* SamplePosition */,IR(0, 0),IR(25, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {20,IR(0, 0),IR(6901, 11)/* SampleMask */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {22,IR(0, 0),IR(6912, 10)/* FragDepth */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {23,IR(0, 0),IR(6922, 17)/* HelperInvocation */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {24,IR(0, 0),IR(6939, 14)/* NumWorkgroups */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {25,IR(0, 0),IR(6953, 14)/* WorkgroupSize */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {26,IR(0, 0),IR(6967, 12)/* WorkgroupId */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {27,IR(0, 0),IR(6979, 18)/* LocalInvocationId */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {28,IR(0, 0),IR(6997, 19)/* GlobalInvocationId */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {29,IR(0, 0),IR(7016, 21)/* LocalInvocationIndex */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {30,IR(0, 0),IR(7037, 8)/* WorkDim */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {31,IR(0, 0),IR(7045, 11)/* GlobalSize */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {32,IR(0, 0),IR(7056, 22)/* EnqueuedWorkgroupSize */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {33,IR(0, 0),IR(7078, 13)/* GlobalOffset */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {34,IR(0, 0),IR(7091, 15)/* GlobalLinearId */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {36,IR(0, 0),IR(7106, 13)/* SubgroupSize */,IR(0, 0),IR(26, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {37,IR(0, 0),IR(7153, 16)/* SubgroupMaxSize */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {38,IR(0, 0),IR(7169, 13)/* NumSubgroups */,IR(0, 0),IR(29, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {39,IR(0, 0),IR(7182, 21)/* NumEnqueuedSubgroups */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {40,IR(0, 0),IR(7203, 11)/* SubgroupId */,IR(0, 0),IR(29, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {41,IR(0, 0),IR(7214, 26)/* SubgroupLocalInvocationId */,IR(0, 0),IR(26, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {42,IR(0, 0),IR(7240, 12)/* VertexIndex */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {43,IR(0, 0),IR(7252, 14)/* InstanceIndex */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4160,IR(0, 0),IR(7266, 10)/* CoreIDARM */,IR(0, 0),IR(31, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4161,IR(0, 0),IR(7292, 13)/* CoreCountARM */,IR(0, 0),IR(31, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4162,IR(0, 0),IR(7305, 13)/* CoreMaxIDARM */,IR(0, 0),IR(31, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4163,IR(0, 0),IR(7318, 10)/* WarpIDARM */,IR(0, 0),IR(31, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4164,IR(0, 0),IR(7328, 13)/* WarpMaxIDARM */,IR(0, 0),IR(31, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4416,IR(0, 0),IR(7341, 15)/* SubgroupEqMask */,IR(1, 1),IR(32, 2),IR(2, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4417,IR(0, 0),IR(7396, 15)/* SubgroupGeMask */,IR(2, 1),IR(32, 2),IR(2, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4418,IR(0, 0),IR(7429, 15)/* SubgroupGtMask */,IR(3, 1),IR(32, 2),IR(2, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4419,IR(0, 0),IR(7462, 15)/* SubgroupLeMask */,IR(4, 1),IR(32, 2),IR(2, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4420,IR(0, 0),IR(7495, 15)/* SubgroupLtMask */,IR(5, 1),IR(32, 2),IR(2, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4424,IR(0, 0),IR(7528, 11)/* BaseVertex */,IR(0, 0),IR(34, 1),IR(3, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4425,IR(0, 0),IR(7554, 13)/* BaseInstance */,IR(0, 0),IR(34, 1),IR(3, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4426,IR(0, 0),IR(7567, 10)/* DrawIndex */,IR(0, 0),IR(35, 3),IR(4, 3),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4432,IR(0, 0),IR(7577, 24)/* PrimitiveShadingRateKHR */,IR(0, 0),IR(38, 1),IR(7, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4438,IR(0, 0),IR(7624, 12)/* DeviceIndex */,IR(0, 0),IR(39, 1),IR(8, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4440,IR(0, 0),IR(7648, 10)/* ViewIndex */,IR(0, 0),IR(40, 1),IR(9, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4444,IR(0, 0),IR(7668, 15)/* ShadingRateKHR */,IR(0, 0),IR(38, 1),IR(7, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4492,IR(0, 0),IR(7683, 15)/* TileOffsetQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4493,IR(0, 0),IR(7714, 18)/* TileDimensionQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4494,IR(0, 0),IR(7732, 18)/* TileApronSizeQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4992,IR(0, 0),IR(7750, 20)/* BaryCoordNoPerspAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4993,IR(0, 0),IR(7770, 28)/* BaryCoordNoPerspCentroidAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4994,IR(0, 0),IR(7798, 26)/* BaryCoordNoPerspSampleAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4995,IR(0, 0),IR(7824, 19)/* BaryCoordSmoothAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4996,IR(0, 0),IR(7843, 27)/* BaryCoordSmoothCentroidAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4997,IR(0, 0),IR(7870, 25)/* BaryCoordSmoothSampleAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4998,IR(0, 0),IR(7895, 22)/* BaryCoordPullModelAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5014,IR(0, 0),IR(7917, 18)/* FragStencilRefEXT */,IR(0, 0),IR(42, 1),IR(11, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5021,IR(0, 0),IR(7952, 29)/* RemainingRecursionLevelsAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5073,IR(0, 0),IR(7999, 16)/* ShaderIndexAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5122,IR(0, 0),IR(8015, 15)/* SamplerHeapEXT */,IR(0, 0),IR(44, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5123,IR(0, 0),IR(8048, 16)/* ResourceHeapEXT */,IR(0, 0),IR(44, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5190,IR(0, 0),IR(8064, 21)/* HitInstanceLevelAMDX */,IR(0, 0),IR(45, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5253,IR(0, 0),IR(8131, 15)/* ViewportMaskNV */,IR(0, 0),IR(46, 2),IR(12, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5257,IR(0, 0),IR(8167, 20)/* SecondaryPositionNV */,IR(0, 0),IR(48, 1),IR(14, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5258,IR(0, 0),IR(8206, 24)/* SecondaryViewportMaskNV */,IR(0, 0),IR(48, 1),IR(14, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5261,IR(0, 0),IR(8230, 18)/* PositionPerViewNV */,IR(0, 0),IR(49, 2),IR(15, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5262,IR(0, 0),IR(8268, 22)/* ViewportMaskPerViewNV */,IR(0, 0),IR(49, 2),IR(15, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5264,IR(0, 0),IR(8290, 16)/* FullyCoveredEXT */,IR(0, 0),IR(51, 1),IR(17, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5274,IR(0, 0),IR(8330, 12)/* TaskCountNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5275,IR(0, 0),IR(8342, 17)/* PrimitiveCountNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5276,IR(0, 0),IR(8359, 19)/* PrimitiveIndicesNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5277,IR(0, 0),IR(8378, 22)/* ClipDistancePerViewNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5278,IR(0, 0),IR(8400, 22)/* CullDistancePerViewNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5279,IR(0, 0),IR(8422, 15)/* LayerPerViewNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5280,IR(0, 0),IR(8437, 16)/* MeshViewCountNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5281,IR(0, 0),IR(8453, 18)/* MeshViewIndicesNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5286,IR(0, 0),IR(8471, 13)/* BaryCoordKHR */,IR(6, 1),IR(53, 1),IR(19, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5287,IR(0, 0),IR(8519, 20)/* BaryCoordNoPerspKHR */,IR(7, 1),IR(53, 1),IR(19, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5292,IR(0, 0),IR(8558, 12)/* FragSizeEXT */,IR(8, 1),IR(54, 1),IR(21, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5293,IR(0, 0),IR(8604, 23)/* FragInvocationCountEXT */,IR(9, 1),IR(54, 1),IR(21, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5294,IR(0, 0),IR(8649, 25)/* PrimitivePointIndicesEXT */,IR(0, 0),IR(55, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5295,IR(0, 0),IR(8674, 24)/* PrimitiveLineIndicesEXT */,IR(0, 0),IR(55, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5296,IR(0, 0),IR(8698, 28)/* PrimitiveTriangleIndicesEXT */,IR(0, 0),IR(55, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5299,IR(0, 0),IR(8726, 17)/* CullPrimitiveEXT */,IR(0, 0),IR(55, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5319,IR(0, 0),IR(8743, 12)/* LaunchIdKHR */,IR(10, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5320,IR(0, 0),IR(8766, 14)/* LaunchSizeKHR */,IR(11, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5321,IR(0, 0),IR(8793, 18)/* WorldRayOriginKHR */,IR(12, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5322,IR(0, 0),IR(8828, 21)/* WorldRayDirectionKHR */,IR(13, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5323,IR(0, 0),IR(8869, 19)/* ObjectRayOriginKHR */,IR(14, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5324,IR(0, 0),IR(8906, 22)/* ObjectRayDirectionKHR */,IR(15, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5325,IR(0, 0),IR(8949, 11)/* RayTminKHR */,IR(16, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5326,IR(0, 0),IR(8970, 11)/* RayTmaxKHR */,IR(17, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5327,IR(0, 0),IR(8991, 23)/* InstanceCustomIndexKHR */,IR(18, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5330,IR(0, 0),IR(9036, 17)/* ObjectToWorldKHR */,IR(19, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5331,IR(0, 0),IR(9069, 17)/* WorldToObjectKHR */,IR(20, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5332,IR(0, 0),IR(9102, 7)/* HitTNV */,IR(0, 0),IR(58, 1),IR(26, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5333,IR(0, 0),IR(9109, 11)/* HitKindKHR */,IR(21, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5334,IR(0, 0),IR(9130, 17)/* CurrentRayTimeNV */,IR(0, 0),IR(59, 1),IR(27, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5335,IR(0, 0),IR(9170, 30)/* HitTriangleVertexPositionsKHR */,IR(0, 0),IR(60, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5337,IR(0, 0),IR(9227, 34)/* HitMicroTriangleVertexPositionsNV */,IR(0, 0),IR(61, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5344,IR(0, 0),IR(9294, 37)/* HitMicroTriangleVertexBarycentricsNV */,IR(0, 0),IR(61, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5351,IR(0, 0),IR(9331, 20)/* IncomingRayFlagsKHR */,IR(22, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5352,IR(0, 0),IR(9370, 20)/* RayGeometryIndexKHR */,IR(0, 0),IR(62, 1),IR(28, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5359,IR(0, 0),IR(9390, 14)/* HitIsSphereNV */,IR(0, 0),IR(63, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5360,IR(0, 0),IR(9432, 11)/* HitIsLSSNV */,IR(0, 0),IR(64, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5361,IR(0, 0),IR(9482, 20)/* HitSpherePositionNV */,IR(0, 0),IR(63, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5374,IR(0, 0),IR(9502, 13)/* WarpsPerSMNV */,IR(0, 0),IR(65, 1),IR(30, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5375,IR(0, 0),IR(9534, 10)/* SMCountNV */,IR(0, 0),IR(65, 1),IR(30, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5376,IR(0, 0),IR(9544, 9)/* WarpIDNV */,IR(0, 0),IR(65, 1),IR(30, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5377,IR(0, 0),IR(9553, 7)/* SMIDNV */,IR(0, 0),IR(65, 1),IR(30, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5396,IR(0, 0),IR(9560, 18)/* HitLSSPositionsNV */,IR(0, 0),IR(64, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5405,IR(0, 0),IR(9578, 34)/* HitKindFrontFacingMicroTriangleNV */,IR(0, 0),IR(61, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5406,IR(0, 0),IR(9612, 33)/* HitKindBackFacingMicroTriangleNV */,IR(0, 0),IR(61, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5420,IR(0, 0),IR(9645, 18)/* HitSphereRadiusNV */,IR(0, 0),IR(63, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5421,IR(0, 0),IR(9663, 14)/* HitLSSRadiiNV */,IR(0, 0),IR(64, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5436,IR(0, 0),IR(9677, 12)/* ClusterIDNV */,IR(0, 0),IR(66, 1),IR(31, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {6021,IR(0, 0),IR(9730, 12)/* CullMaskKHR */,IR(0, 0),IR(67, 1),IR(32, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {6186,IR(0, 0),IR(9757, 33)/* DeviceBarrierExecutionValidINTEL */,IR(23, 1),IR(68, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {0,IR(0, 0),IR(9833, 7)/* Matrix */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {1,IR(0, 0),IR(6512, 7)/* Shader */,IR(0, 0),IR(69, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {2,IR(0, 0),IR(6587, 9)/* Geometry */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {3,IR(0, 0),IR(6596, 13)/* Tessellation */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4,IR(0, 0),IR(6400, 10)/* Addresses */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5,IR(0, 0),IR(9840, 8)/* Linkage */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6,IR(0, 0),IR(6278, 7)/* Kernel */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {7,IR(0, 0),IR(9848, 9)/* Vector16 */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {8,IR(0, 0),IR(9857, 14)/* Float16Buffer */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {9,IR(0, 0),IR(9871, 8)/* Float16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {10,IR(0, 0),IR(9879, 8)/* Float64 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {11,IR(0, 0),IR(9887, 6)/* Int64 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {12,IR(0, 0),IR(9893, 13)/* Int64Atomics */,IR(0, 0),IR(70, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {13,IR(0, 0),IR(9906, 11)/* ImageBasic */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {14,IR(0, 0),IR(9917, 15)/* ImageReadWrite */,IR(0, 0),IR(71, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {15,IR(0, 0),IR(9932, 12)/* ImageMipmap */,IR(0, 0),IR(71, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {17,IR(0, 0),IR(9944, 6)/* Pipes */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {18,IR(0, 0),IR(9950, 7)/* Groups */,IR(0, 0),IR(1, 0),IR(33, 1),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {19,IR(0, 0),IR(9957, 14)/* DeviceEnqueue */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {20,IR(0, 0),IR(9971, 15)/* LiteralSampler */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {21,IR(0, 0),IR(9986, 14)/* AtomicStorage */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {22,IR(0, 0),IR(10000, 6)/* Int16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {23,IR(0, 0),IR(10006, 22)/* TessellationPointSize */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {24,IR(0, 0),IR(10028, 18)/* GeometryPointSize */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {25,IR(0, 0),IR(10046, 20)/* ImageGatherExtended */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {27,IR(0, 0),IR(10066, 24)/* StorageImageMultisample */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {28,IR(0, 0),IR(10090, 34)/* UniformBufferArrayDynamicIndexing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {29,IR(0, 0),IR(10124, 33)/* SampledImageArrayDynamicIndexing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {30,IR(0, 0),IR(10157, 34)/* StorageBufferArrayDynamicIndexing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {31,IR(0, 0),IR(10191, 33)/* StorageImageArrayDynamicIndexing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {32,IR(0, 0),IR(6529, 13)/* ClipDistance */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {33,IR(0, 0),IR(6542, 13)/* CullDistance */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {34,IR(0, 0),IR(10224, 15)/* ImageCubeArray */,IR(0, 0),IR(73, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {35,IR(0, 0),IR(6868, 18)/* SampleRateShading */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {36,IR(0, 0),IR(10256, 10)/* ImageRect */,IR(0, 0),IR(74, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {37,IR(0, 0),IR(10266, 12)/* SampledRect */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {38,IR(0, 0),IR(10278, 15)/* GenericPointer */,IR(0, 0),IR(1, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {39,IR(0, 0),IR(10293, 5)/* Int8 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {40,IR(0, 0),IR(10298, 16)/* InputAttachment */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {41,IR(0, 0),IR(10314, 16)/* SparseResidency */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {42,IR(0, 0),IR(10330, 7)/* MinLod */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {43,IR(0, 0),IR(10337, 10)/* Sampled1D */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {44,IR(0, 0),IR(10347, 8)/* Image1D */,IR(0, 0),IR(75, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {45,IR(0, 0),IR(10239, 17)/* SampledCubeArray */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {46,IR(0, 0),IR(10355, 14)/* SampledBuffer */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {47,IR(0, 0),IR(10369, 12)/* ImageBuffer */,IR(0, 0),IR(76, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {48,IR(0, 0),IR(10381, 13)/* ImageMSArray */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {49,IR(0, 0),IR(10394, 28)/* StorageImageExtendedFormats */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {50,IR(0, 0),IR(10422, 11)/* ImageQuery */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {51,IR(0, 0),IR(10433, 18)/* DerivativeControl */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {52,IR(0, 0),IR(10451, 22)/* InterpolationFunction */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {53,IR(0, 0),IR(10473, 18)/* TransformFeedback */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {54,IR(0, 0),IR(10491, 16)/* GeometryStreams */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {55,IR(0, 0),IR(10507, 30)/* StorageImageReadWithoutFormat */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {56,IR(0, 0),IR(10537, 31)/* StorageImageWriteWithoutFormat */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {57,IR(0, 0),IR(6738, 14)/* MultiViewport */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {58,IR(0, 0),IR(10568, 17)/* SubgroupDispatch */,IR(0, 0),IR(77, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {59,IR(0, 0),IR(10585, 13)/* NamedBarrier */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {60,IR(0, 0),IR(10598, 12)/* PipeStorage */,IR(0, 0),IR(78, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {61,IR(0, 0),IR(7119, 16)/* GroupNonUniform */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {62,IR(0, 0),IR(10610, 20)/* GroupNonUniformVote */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {63,IR(0, 0),IR(10630, 26)/* GroupNonUniformArithmetic */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {64,IR(0, 0),IR(7374, 22)/* GroupNonUniformBallot */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {65,IR(0, 0),IR(10656, 23)/* GroupNonUniformShuffle */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {66,IR(0, 0),IR(10679, 31)/* GroupNonUniformShuffleRelative */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {67,IR(0, 0),IR(10710, 25)/* GroupNonUniformClustered */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {68,IR(0, 0),IR(10735, 20)/* GroupNonUniformQuad */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {69,IR(0, 0),IR(6684, 12)/* ShaderLayer */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {70,IR(0, 0),IR(6752, 20)/* ShaderViewportIndex */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {71,IR(0, 0),IR(10755, 18)/* UniformDecoration */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4165,IR(0, 0),IR(7276, 16)/* CoreBuiltinsARM */,IR(0, 0),IR(1, 0),IR(34, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4166,IR(0, 0),IR(10773, 28)/* TileImageColorReadAccessEXT */,IR(0, 0),IR(1, 0),IR(35, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4167,IR(0, 0),IR(10801, 28)/* TileImageDepthReadAccessEXT */,IR(0, 0),IR(1, 0),IR(35, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4168,IR(0, 0),IR(10829, 30)/* TileImageStencilReadAccessEXT */,IR(0, 0),IR(1, 0),IR(35, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4174,IR(0, 0),IR(10859, 11)/* TensorsARM */,IR(0, 0),IR(1, 0),IR(36, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4175,IR(0, 0),IR(10870, 37)/* StorageTensorArrayDynamicIndexingARM */,IR(0, 0),IR(1, 0),IR(36, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4176,IR(0, 0),IR(10907, 40)/* StorageTensorArrayNonUniformIndexingARM */,IR(0, 0),IR(1, 0),IR(36, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4191,IR(0, 0),IR(10947, 9)/* GraphARM */,IR(0, 0),IR(1, 0),IR(37, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4201,IR(0, 0),IR(10956, 28)/* CooperativeMatrixLayoutsARM */,IR(0, 0),IR(1, 0),IR(38, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4212,IR(0, 0),IR(10984, 10)/* Float8EXT */,IR(0, 0),IR(1, 0),IR(39, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4213,IR(0, 0),IR(10994, 27)/* Float8CooperativeMatrixEXT */,IR(0, 0),IR(80, 2),IR(39, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4228,IR(0, 0),IR(11042, 10)/* Float6EXT */,IR(0, 0),IR(1, 0),IR(40, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4229,IR(0, 0),IR(11052, 10)/* Float4EXT */,IR(0, 0),IR(1, 0),IR(40, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4230,IR(0, 0),IR(11062, 22)/* Float8UnsignedE8M0EXT */,IR(0, 0),IR(1, 0),IR(40, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4231,IR(0, 0),IR(11084, 10)/* MXInt8EXT */,IR(0, 0),IR(1, 0),IR(40, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4232,IR(0, 0),IR(11094, 18)/* BitcastExtractEXT */,IR(0, 0),IR(1, 0),IR(40, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4422,IR(0, 0),IR(7601, 23)/* FragmentShadingRateKHR */,IR(0, 0),IR(3, 1),IR(7, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4423,IR(0, 0),IR(7135, 18)/* SubgroupBallotKHR */,IR(0, 0),IR(1, 0),IR(2, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4427,IR(0, 0),IR(7539, 15)/* DrawParameters */,IR(0, 0),IR(3, 1),IR(3, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4428,IR(0, 0),IR(11112, 33)/* WorkgroupMemoryExplicitLayoutKHR */,IR(0, 0),IR(3, 1),IR(41, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4429,IR(0, 0),IR(11145, 43)/* WorkgroupMemoryExplicitLayout8BitAccessKHR */,IR(0, 0),IR(82, 1),IR(41, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4430,IR(0, 0),IR(11188, 44)/* WorkgroupMemoryExplicitLayout16BitAccessKHR */,IR(0, 0),IR(82, 1),IR(41, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4431,IR(0, 0),IR(11232, 16)/* SubgroupVoteKHR */,IR(0, 0),IR(1, 0),IR(42, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4433,IR(0, 0),IR(11248, 25)/* StorageBuffer16BitAccess */,IR(24, 1),IR(1, 0),IR(43, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4434,IR(0, 0),IR(11301, 35)/* UniformAndStorageBuffer16BitAccess */,IR(25, 1),IR(83, 1),IR(43, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4435,IR(0, 0),IR(11353, 22)/* StoragePushConstant16 */,IR(0, 0),IR(1, 0),IR(43, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4436,IR(0, 0),IR(11375, 21)/* StorageInputOutput16 */,IR(0, 0),IR(1, 0),IR(43, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4437,IR(0, 0),IR(7636, 12)/* DeviceGroup */,IR(0, 0),IR(1, 0),IR(8, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4439,IR(0, 0),IR(7658, 10)/* MultiView */,IR(0, 0),IR(3, 1),IR(9, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4441,IR(0, 0),IR(11396, 30)/* VariablePointersStorageBuffer */,IR(0, 0),IR(3, 1),IR(44, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4442,IR(0, 0),IR(11426, 17)/* VariablePointers */,IR(0, 0),IR(84, 1),IR(44, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4445,IR(0, 0),IR(11443, 17)/* AtomicStorageOps */,IR(0, 0),IR(85, 1),IR(45, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4447,IR(0, 0),IR(11460, 28)/* SampleMaskPostDepthCoverage */,IR(0, 0),IR(1, 0),IR(46, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4448,IR(0, 0),IR(11488, 24)/* StorageBuffer8BitAccess */,IR(0, 0),IR(1, 0),IR(47, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4449,IR(0, 0),IR(11512, 34)/* UniformAndStorageBuffer8BitAccess */,IR(0, 0),IR(86, 1),IR(47, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4450,IR(0, 0),IR(11546, 21)/* StoragePushConstant8 */,IR(0, 0),IR(1, 0),IR(47, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4464,IR(0, 0),IR(11567, 15)/* DenormPreserve */,IR(0, 0),IR(1, 0),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4465,IR(0, 0),IR(11582, 18)/* DenormFlushToZero */,IR(0, 0),IR(1, 0),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4466,IR(0, 0),IR(11600, 25)/* SignedZeroInfNanPreserve */,IR(0, 0),IR(1, 0),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4467,IR(0, 0),IR(11625, 16)/* RoundingModeRTE */,IR(0, 0),IR(1, 0),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4468,IR(0, 0),IR(11641, 16)/* RoundingModeRTZ */,IR(0, 0),IR(1, 0),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4471,IR(0, 0),IR(11657, 23)/* RayQueryProvisionalKHR */,IR(0, 0),IR(3, 1),IR(49, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4472,IR(0, 0),IR(11680, 12)/* RayQueryKHR */,IR(0, 0),IR(3, 1),IR(49, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4473,IR(0, 0),IR(11692, 19)/* UntypedPointersKHR */,IR(0, 0),IR(1, 0),IR(50, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4478,IR(0, 0),IR(11711, 32)/* RayTraversalPrimitiveCullingKHR */,IR(0, 0),IR(87, 2),IR(51, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4479,IR(0, 0),IR(6622, 14)/* RayTracingKHR */,IR(0, 0),IR(3, 1),IR(28, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4484,IR(0, 0),IR(11743, 26)/* TextureSampleWeightedQCOM */,IR(0, 0),IR(1, 0),IR(53, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4485,IR(0, 0),IR(11769, 21)/* TextureBoxFilterQCOM */,IR(0, 0),IR(1, 0),IR(53, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4486,IR(0, 0),IR(11790, 22)/* TextureBlockMatchQCOM */,IR(0, 0),IR(1, 0),IR(53, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4495,IR(0, 0),IR(7698, 16)/* TileShadingQCOM */,IR(0, 0),IR(3, 1),IR(54, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4496,IR(0, 0),IR(11812, 32)/* CooperativeMatrixConversionQCOM */,IR(0, 0),IR(89, 1),IR(55, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4498,IR(0, 0),IR(11844, 23)/* TextureBlockMatch2QCOM */,IR(0, 0),IR(1, 0),IR(56, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4504,IR(0, 0),IR(11867, 19)/* BFloat16MulAddQCOM */,IR(0, 0),IR(1, 0),IR(57, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4506,IR(0, 0),IR(11886, 17)/* SubgroupSizeQCOM */,IR(0, 0),IR(1, 0),IR(58, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4509,IR(0, 0),IR(11903, 26)/* VectorImageOperationsQCOM */,IR(0, 0),IR(1, 0),IR(59, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4539,IR(0, 0),IR(11929, 23)/* MultipleWaitQueuesQCOM */,IR(0, 0),IR(1, 0),IR(60, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4543,IR(0, 0),IR(11952, 22)/* ImageGatherLinearQCOM */,IR(0, 0),IR(1, 0),IR(61, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4544,IR(0, 0),IR(11974, 29)/* ImageGatherExtendedModesQCOM */,IR(0, 0),IR(1, 0),IR(61, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5008,IR(0, 0),IR(12003, 16)/* Float16ImageAMD */,IR(0, 0),IR(3, 1),IR(62, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5009,IR(0, 0),IR(12019, 22)/* ImageGatherBiasLodAMD */,IR(0, 0),IR(3, 1),IR(63, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5010,IR(0, 0),IR(12041, 16)/* FragmentMaskAMD */,IR(0, 0),IR(3, 1),IR(64, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5013,IR(0, 0),IR(7935, 17)/* StencilExportEXT */,IR(0, 0),IR(3, 1),IR(11, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5015,IR(0, 0),IR(12057, 21)/* ImageReadWriteLodAMD */,IR(0, 0),IR(3, 1),IR(65, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5016,IR(0, 0),IR(12078, 14)/* Int64ImageEXT */,IR(0, 0),IR(70, 1),IR(66, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5055,IR(0, 0),IR(12092, 15)/* ShaderClockKHR */,IR(0, 0),IR(1, 0),IR(67, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5067,IR(0, 0),IR(7981, 18)/* ShaderEnqueueAMDX */,IR(0, 0),IR(3, 1),IR(68, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5087,IR(0, 0),IR(12107, 15)/* QuadControlKHR */,IR(0, 0),IR(1, 0),IR(69, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5112,IR(0, 0),IR(12122, 14)/* Int4TypeINTEL */,IR(0, 0),IR(1, 0),IR(70, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5114,IR(0, 0),IR(12136, 27)/* Int4CooperativeMatrixINTEL */,IR(0, 0),IR(90, 2),IR(70, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5116,IR(0, 0),IR(12163, 16)/* BFloat16TypeKHR */,IR(0, 0),IR(1, 0),IR(71, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5117,IR(0, 0),IR(12179, 22)/* BFloat16DotProductKHR */,IR(0, 0),IR(92, 1),IR(71, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5118,IR(0, 0),IR(12201, 29)/* BFloat16CooperativeMatrixKHR */,IR(0, 0),IR(93, 2),IR(71, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5120,IR(0, 0),IR(12230, 9)/* AbortKHR */,IR(0, 0),IR(1, 0),IR(72, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5128,IR(0, 0),IR(8030, 18)/* DescriptorHeapEXT */,IR(0, 0),IR(95, 1),IR(73, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5146,IR(0, 0),IR(12239, 16)/* ConstantDataKHR */,IR(0, 0),IR(1, 0),IR(74, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5156,IR(0, 0),IR(12255, 16)/* PoisonFreezeKHR */,IR(0, 0),IR(1, 0),IR(75, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5181,IR(0, 0),IR(12271, 15)/* WeakLinkageAMD */,IR(0, 0),IR(96, 1),IR(76, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5191,IR(0, 0),IR(8085, 46)/* RayTracingMultiLevelAccelerationStructureAMDX */,IR(0, 0),IR(62, 1),IR(77, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5192,IR(0, 0),IR(12286, 44)/* RayQueryMultiLevelAccelerationStructureAMDX */,IR(0, 0),IR(97, 1),IR(77, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5249,IR(0, 0),IR(12330, 29)/* SampleMaskOverrideCoverageNV */,IR(0, 0),IR(25, 1),IR(78, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5251,IR(0, 0),IR(12359, 28)/* GeometryShaderPassthroughNV */,IR(0, 0),IR(72, 1),IR(79, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5254,IR(0, 0),IR(6696, 28)/* ShaderViewportIndexLayerEXT */,IR(26, 1),IR(98, 1),IR(80, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5255,IR(0, 0),IR(8146, 21)/* ShaderViewportMaskNV */,IR(0, 0),IR(99, 1),IR(82, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5259,IR(0, 0),IR(8187, 19)/* ShaderStereoViewNV */,IR(0, 0),IR(100, 1),IR(14, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5260,IR(0, 0),IR(8248, 20)/* PerViewAttributesNV */,IR(0, 0),IR(40, 1),IR(83, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5265,IR(0, 0),IR(8306, 24)/* FragmentFullyCoveredEXT */,IR(0, 0),IR(3, 1),IR(17, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5266,IR(0, 0),IR(6636, 14)/* MeshShadingNV */,IR(0, 0),IR(3, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5282,IR(0, 0),IR(12414, 17)/* ImageFootprintNV */,IR(0, 0),IR(1, 0),IR(84, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5283,IR(0, 0),IR(6650, 15)/* MeshShadingEXT */,IR(0, 0),IR(3, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5284,IR(0, 0),IR(8496, 23)/* FragmentBarycentricKHR */,IR(27, 1),IR(1, 0),IR(19, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5288,IR(0, 0),IR(12453, 31)/* ComputeDerivativeGroupQuadsKHR */,IR(28, 1),IR(3, 1),IR(85, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5291,IR(0, 0),IR(8585, 19)/* FragmentDensityEXT */,IR(29, 1),IR(3, 1),IR(21, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5297,IR(0, 0),IR(12528, 30)/* GroupNonUniformPartitionedEXT */,IR(30, 1),IR(1, 0),IR(87, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5301,IR(0, 0),IR(12587, 17)/* ShaderNonUniform */,IR(31, 1),IR(3, 1),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5302,IR(0, 0),IR(12624, 23)/* RuntimeDescriptorArray */,IR(32, 1),IR(3, 1),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5303,IR(0, 0),IR(12673, 36)/* InputAttachmentArrayDynamicIndexing */,IR(33, 1),IR(101, 1),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5304,IR(0, 0),IR(12748, 39)/* UniformTexelBufferArrayDynamicIndexing */,IR(34, 1),IR(76, 1),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5305,IR(0, 0),IR(12829, 39)/* StorageTexelBufferArrayDynamicIndexing */,IR(35, 1),IR(102, 1),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5306,IR(0, 0),IR(12910, 37)/* UniformBufferArrayNonUniformIndexing */,IR(36, 1),IR(103, 1),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5307,IR(0, 0),IR(12987, 36)/* SampledImageArrayNonUniformIndexing */,IR(37, 1),IR(103, 1),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5308,IR(0, 0),IR(13062, 37)/* StorageBufferArrayNonUniformIndexing */,IR(38, 1),IR(103, 1),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5309,IR(0, 0),IR(13139, 36)/* StorageImageArrayNonUniformIndexing */,IR(39, 1),IR(103, 1),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5310,IR(0, 0),IR(13214, 39)/* InputAttachmentArrayNonUniformIndexing */,IR(40, 1),IR(104, 2),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5311,IR(0, 0),IR(13295, 42)/* UniformTexelBufferArrayNonUniformIndexing */,IR(41, 1),IR(106, 2),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5312,IR(0, 0),IR(13382, 42)/* StorageTexelBufferArrayNonUniformIndexing */,IR(42, 1),IR(108, 2),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5336,IR(0, 0),IR(9200, 27)/* RayTracingPositionFetchKHR */,IR(0, 0),IR(3, 1),IR(90, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5340,IR(0, 0),IR(6609, 13)/* RayTracingNV */,IR(0, 0),IR(3, 1),IR(26, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5341,IR(0, 0),IR(9147, 23)/* RayTracingMotionBlurNV */,IR(0, 0),IR(3, 1),IR(27, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5345,IR(0, 0),IR(13469, 18)/* VulkanMemoryModel */,IR(43, 1),IR(1, 0),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5346,IR(0, 0),IR(13508, 29)/* VulkanMemoryModelDeviceScope */,IR(44, 1),IR(1, 0),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5347,IR(0, 0),IR(6472, 31)/* PhysicalStorageBufferAddresses */,IR(45, 1),IR(3, 1),IR(0, 2),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5350,IR(0, 0),IR(13603, 32)/* ComputeDerivativeGroupLinearKHR */,IR(46, 1),IR(3, 1),IR(85, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5353,IR(0, 0),IR(13666, 25)/* RayTracingProvisionalKHR */,IR(0, 0),IR(3, 1),IR(28, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5357,IR(0, 0),IR(13691, 20)/* CooperativeMatrixNV */,IR(0, 0),IR(3, 1),IR(92, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5363,IR(0, 0),IR(13711, 33)/* FragmentShaderSampleInterlockEXT */,IR(0, 0),IR(3, 1),IR(93, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5372,IR(0, 0),IR(13744, 38)/* FragmentShaderShadingRateInterlockEXT */,IR(0, 0),IR(3, 1),IR(93, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5373,IR(0, 0),IR(9515, 19)/* ShaderSMBuiltinsNV */,IR(0, 0),IR(3, 1),IR(30, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5378,IR(0, 0),IR(13782, 32)/* FragmentShaderPixelInterlockEXT */,IR(0, 0),IR(3, 1),IR(93, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5379,IR(0, 0),IR(13814, 25)/* DemoteToHelperInvocation */,IR(47, 1),IR(3, 1),IR(94, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5380,IR(0, 0),IR(13867, 23)/* DisplacementMicromapNV */,IR(0, 0),IR(3, 1),IR(95, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5381,IR(0, 0),IR(13890, 29)/* RayTracingOpacityMicromapKHR */,IR(48, 1),IR(3, 1),IR(96, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5383,IR(0, 0),IR(13948, 26)/* ShaderInvocationReorderNV */,IR(0, 0),IR(62, 1),IR(98, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5388,IR(0, 0),IR(13974, 27)/* ShaderInvocationReorderEXT */,IR(0, 0),IR(62, 1),IR(99, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5390,IR(0, 0),IR(14001, 18)/* BindlessTextureNV */,IR(0, 0),IR(1, 0),IR(100, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5391,IR(0, 0),IR(14019, 25)/* RayQueryPositionFetchKHR */,IR(0, 0),IR(3, 1),IR(90, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5394,IR(0, 0),IR(14044, 20)/* CooperativeVectorNV */,IR(0, 0),IR(1, 0),IR(101, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5404,IR(0, 0),IR(14064, 22)/* AtomicFloat16VectorNV */,IR(0, 0),IR(1, 0),IR(102, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5409,IR(0, 0),IR(9261, 33)/* RayTracingDisplacementMicromapNV */,IR(0, 0),IR(62, 1),IR(95, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5414,IR(0, 0),IR(14086, 18)/* RawAccessChainsNV */,IR(0, 0),IR(1, 0),IR(103, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5418,IR(0, 0),IR(9404, 28)/* RayTracingSpheresGeometryNV */,IR(0, 0),IR(1, 0),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5419,IR(0, 0),IR(9443, 39)/* RayTracingLinearSweptSpheresGeometryNV */,IR(0, 0),IR(1, 0),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5423,IR(0, 0),IR(14104, 20)/* PushConstantBanksNV */,IR(0, 0),IR(3, 1),IR(104, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5425,IR(0, 0),IR(14124, 14)/* LongVectorEXT */,IR(0, 0),IR(1, 0),IR(105, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5426,IR(0, 0),IR(14138, 23)/* Shader64BitIndexingEXT */,IR(0, 0),IR(1, 0),IR(106, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5429,IR(0, 0),IR(14161, 32)/* CooperativeMatrixConversionsEXT */,IR(0, 0),IR(1, 0),IR(107, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5430,IR(0, 0),IR(14193, 31)/* CooperativeMatrixReductionsEXT */,IR(49, 1),IR(1, 0),IR(108, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5431,IR(0, 0),IR(14254, 31)/* CooperativeMatrixConversionsNV */,IR(0, 0),IR(1, 0),IR(110, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5432,IR(0, 0),IR(14285, 41)/* CooperativeMatrixPerElementOperationsEXT */,IR(50, 1),IR(1, 0),IR(108, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5433,IR(0, 0),IR(14366, 36)/* CooperativeMatrixTensorAddressingNV */,IR(0, 0),IR(1, 0),IR(110, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5434,IR(0, 0),IR(14402, 30)/* CooperativeMatrixBlockLoadsNV */,IR(0, 0),IR(1, 0),IR(110, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5435,IR(0, 0),IR(14432, 28)/* CooperativeVectorTrainingNV */,IR(0, 0),IR(1, 0),IR(101, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5437,IR(0, 0),IR(9689, 41)/* RayTracingClusterAccelerationStructureNV */,IR(0, 0),IR(62, 1),IR(31, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5438,IR(0, 0),IR(14460, 34)/* CooperativeMatrixGetCoordinateEXT */,IR(0, 0),IR(1, 0),IR(107, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5439,IR(0, 0),IR(14494, 19)/* TensorAddressingNV */,IR(0, 0),IR(1, 0),IR(111, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5447,IR(0, 0),IR(14513, 32)/* CooperativeMatrixDecodeVectorNV */,IR(0, 0),IR(110, 1),IR(112, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5454,IR(0, 0),IR(14545, 21)/* CooperativeVectorEXT */,IR(0, 0),IR(1, 0),IR(113, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5455,IR(0, 0),IR(14566, 29)/* CooperativeVectorTrainingEXT */,IR(0, 0),IR(111, 1),IR(113, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5568,IR(0, 0),IR(14595, 21)/* SubgroupShuffleINTEL */,IR(0, 0),IR(1, 0),IR(114, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5569,IR(0, 0),IR(14616, 27)/* SubgroupBufferBlockIOINTEL */,IR(0, 0),IR(1, 0),IR(114, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5570,IR(0, 0),IR(14643, 26)/* SubgroupImageBlockIOINTEL */,IR(0, 0),IR(1, 0),IR(114, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5579,IR(0, 0),IR(14669, 31)/* SubgroupImageMediaBlockIOINTEL */,IR(0, 0),IR(1, 0),IR(115, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5582,IR(0, 0),IR(14700, 21)/* RoundToInfinityINTEL */,IR(0, 0),IR(1, 0),IR(116, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5583,IR(0, 0),IR(14721, 23)/* FloatingPointModeINTEL */,IR(0, 0),IR(1, 0),IR(116, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5584,IR(0, 0),IR(14744, 23)/* IntegerFunctions2INTEL */,IR(0, 0),IR(1, 0),IR(117, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5603,IR(0, 0),IR(14767, 22)/* FunctionPointersINTEL */,IR(0, 0),IR(1, 0),IR(118, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5604,IR(0, 0),IR(14789, 24)/* IndirectReferencesINTEL */,IR(0, 0),IR(1, 0),IR(118, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5606,IR(0, 0),IR(14813, 9)/* AsmINTEL */,IR(0, 0),IR(1, 0),IR(119, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5612,IR(0, 0),IR(14822, 23)/* AtomicFloat32MinMaxEXT */,IR(0, 0),IR(1, 0),IR(120, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5613,IR(0, 0),IR(14845, 23)/* AtomicFloat64MinMaxEXT */,IR(0, 0),IR(1, 0),IR(120, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5616,IR(0, 0),IR(14868, 23)/* AtomicFloat16MinMaxEXT */,IR(0, 0),IR(1, 0),IR(120, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5617,IR(0, 0),IR(14891, 19)/* VectorComputeINTEL */,IR(0, 0),IR(112, 1),IR(121, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5619,IR(0, 0),IR(14910, 15)/* VectorAnyINTEL */,IR(0, 0),IR(1, 0),IR(121, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5629,IR(0, 0),IR(14925, 16)/* ExpectAssumeKHR */,IR(0, 0),IR(1, 0),IR(122, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5696,IR(0, 0),IR(14941, 33)/* SubgroupAvcMotionEstimationINTEL */,IR(0, 0),IR(1, 0),IR(123, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5697,IR(0, 0),IR(14974, 38)/* SubgroupAvcMotionEstimationIntraINTEL */,IR(0, 0),IR(1, 0),IR(123, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5698,IR(0, 0),IR(15012, 39)/* SubgroupAvcMotionEstimationChromaINTEL */,IR(0, 0),IR(1, 0),IR(123, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5817,IR(0, 0),IR(15051, 25)/* VariableLengthArrayINTEL */,IR(0, 0),IR(1, 0),IR(124, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5821,IR(0, 0),IR(15076, 26)/* FunctionFloatControlINTEL */,IR(0, 0),IR(1, 0),IR(116, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5824,IR(0, 0),IR(15102, 27)/* FPGAMemoryAttributesALTERA */,IR(51, 1),IR(1, 0),IR(125, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5837,IR(0, 0),IR(15155, 20)/* FPFastMathModeINTEL */,IR(0, 0),IR(0, 1),IR(127, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5844,IR(0, 0),IR(15175, 33)/* ArbitraryPrecisionIntegersALTERA */,IR(52, 1),IR(1, 0),IR(128, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5845,IR(0, 0),IR(15240, 38)/* ArbitraryPrecisionFloatingPointALTERA */,IR(53, 1),IR(1, 0),IR(130, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5886,IR(0, 0),IR(15315, 30)/* UnstructuredLoopControlsINTEL */,IR(0, 0),IR(1, 0),IR(132, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5888,IR(0, 0),IR(15345, 23)/* FPGALoopControlsALTERA */,IR(54, 1),IR(1, 0),IR(133, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5892,IR(0, 0),IR(15390, 22)/* KernelAttributesINTEL */,IR(0, 0),IR(1, 0),IR(135, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5897,IR(0, 0),IR(15412, 26)/* FPGAKernelAttributesINTEL */,IR(0, 0),IR(1, 0),IR(135, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5898,IR(0, 0),IR(15438, 25)/* FPGAMemoryAccessesALTERA */,IR(55, 1),IR(1, 0),IR(136, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5904,IR(0, 0),IR(15487, 28)/* FPGAClusterAttributesALTERA */,IR(56, 1),IR(1, 0),IR(138, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5906,IR(0, 0),IR(15542, 15)/* LoopFuseALTERA */,IR(57, 1),IR(1, 0),IR(140, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5908,IR(0, 0),IR(15571, 21)/* FPGADSPControlALTERA */,IR(58, 1),IR(1, 0),IR(142, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5910,IR(0, 0),IR(15612, 26)/* MemoryAccessAliasingINTEL */,IR(0, 0),IR(1, 0),IR(144, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5916,IR(0, 0),IR(15638, 41)/* FPGAInvocationPipeliningAttributesALTERA */,IR(59, 1),IR(1, 0),IR(145, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5920,IR(0, 0),IR(15719, 25)/* FPGABufferLocationALTERA */,IR(60, 1),IR(1, 0),IR(147, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5922,IR(0, 0),IR(15768, 35)/* ArbitraryPrecisionFixedPointALTERA */,IR(61, 1),IR(1, 0),IR(149, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5935,IR(0, 0),IR(15837, 24)/* USMStorageClassesALTERA */,IR(62, 1),IR(1, 0),IR(151, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5939,IR(0, 0),IR(15884, 30)/* RuntimeAlignedAttributeALTERA */,IR(63, 1),IR(1, 0),IR(153, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5943,IR(0, 0),IR(15943, 14)/* IOPipesALTERA */,IR(64, 1),IR(1, 0),IR(155, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5945,IR(0, 0),IR(15970, 20)/* BlockingPipesALTERA */,IR(65, 1),IR(1, 0),IR(157, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5948,IR(0, 0),IR(16009, 14)/* FPGARegALTERA */,IR(66, 1),IR(1, 0),IR(159, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6016,IR(0, 0),IR(16036, 19)/* DotProductInputAll */,IR(67, 1),IR(1, 0),IR(161, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6017,IR(0, 0),IR(16077, 22)/* DotProductInput4x8Bit */,IR(68, 1),IR(113, 1),IR(161, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6018,IR(0, 0),IR(16124, 28)/* DotProductInput4x8BitPacked */,IR(69, 1),IR(1, 0),IR(161, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6019,IR(0, 0),IR(16183, 11)/* DotProduct */,IR(70, 1),IR(1, 0),IR(161, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6020,IR(0, 0),IR(9742, 15)/* RayCullMaskKHR */,IR(0, 0),IR(1, 0),IR(32, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6022,IR(0, 0),IR(11021, 21)/* CooperativeMatrixKHR */,IR(0, 0),IR(1, 0),IR(162, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6024,IR(0, 0),IR(16208, 24)/* ReplicatedCompositesEXT */,IR(0, 0),IR(1, 0),IR(163, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6025,IR(0, 0),IR(16232, 16)/* BitInstructions */,IR(0, 0),IR(1, 0),IR(164, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6026,IR(0, 0),IR(16248, 25)/* GroupNonUniformRotateKHR */,IR(0, 0),IR(79, 1),IR(165, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6029,IR(0, 0),IR(16273, 15)/* FloatControls2 */,IR(0, 0),IR(1, 0),IR(166, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6030,IR(0, 0),IR(16288, 7)/* FMAKHR */,IR(0, 0),IR(1, 0),IR(167, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6032,IR(0, 0),IR(16295, 42)/* RayTracingOpacityMicromapExecutionModeKHR */,IR(0, 0),IR(3, 1),IR(168, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6033,IR(0, 0),IR(16337, 20)/* AtomicFloat32AddEXT */,IR(0, 0),IR(1, 0),IR(169, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6034,IR(0, 0),IR(16357, 20)/* AtomicFloat64AddEXT */,IR(0, 0),IR(1, 0),IR(169, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6089,IR(0, 0),IR(16377, 20)/* LongCompositesINTEL */,IR(0, 0),IR(1, 0),IR(170, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6094,IR(0, 0),IR(16397, 11)/* OptNoneEXT */,IR(71, 1),IR(1, 0),IR(171, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6095,IR(0, 0),IR(16421, 20)/* AtomicFloat16AddEXT */,IR(0, 0),IR(1, 0),IR(173, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6114,IR(0, 0),IR(16441, 21)/* DebugInfoModuleINTEL */,IR(0, 0),IR(1, 0),IR(174, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6115,IR(0, 0),IR(16462, 24)/* BFloat16ConversionINTEL */,IR(0, 0),IR(1, 0),IR(175, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6141,IR(0, 0),IR(16486, 16)/* SplitBarrierEXT */,IR(72, 1),IR(1, 0),IR(176, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6144,IR(0, 0),IR(16520, 19)/* ArithmeticFenceEXT */,IR(0, 0),IR(1, 0),IR(178, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6150,IR(0, 0),IR(16539, 30)/* FPGAClusterAttributesV2ALTERA */,IR(73, 1),IR(114, 1),IR(138, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6161,IR(0, 0),IR(16598, 28)/* FPGAKernelAttributesv2INTEL */,IR(0, 0),IR(115, 1),IR(135, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6162,IR(0, 0),IR(16626, 19)/* TaskSequenceALTERA */,IR(74, 1),IR(1, 0),IR(179, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6169,IR(0, 0),IR(16663, 16)/* FPMaxErrorINTEL */,IR(0, 0),IR(1, 0),IR(181, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6171,IR(0, 0),IR(16679, 25)/* FPGALatencyControlALTERA */,IR(75, 1),IR(1, 0),IR(182, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6174,IR(0, 0),IR(16728, 29)/* FPGAArgumentInterfacesALTERA */,IR(76, 1),IR(1, 0),IR(184, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6185,IR(0, 0),IR(9814, 19)/* DeviceBarrierINTEL */,IR(0, 0),IR(1, 0),IR(186, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6187,IR(0, 0),IR(16785, 30)/* GlobalVariableHostAccessINTEL */,IR(0, 0),IR(1, 0),IR(187, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6189,IR(0, 0),IR(16815, 36)/* GlobalVariableFPGADecorationsALTERA */,IR(77, 1),IR(1, 0),IR(188, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6207,IR(0, 0),IR(16886, 28)/* SubgroupBitcastShuffleINTEL */,IR(0, 0),IR(1, 0),IR(190, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6209,IR(0, 0),IR(16914, 36)/* Float8MatrixMultiplyAccumulateINTEL */,IR(0, 0),IR(1, 0),IR(191, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6210,IR(0, 0),IR(16950, 36)/* Float4MatrixMultiplyAccumulateINTEL */,IR(0, 0),IR(1, 0),IR(192, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6215,IR(0, 0),IR(16986, 26)/* FloatConversionsFToFINTEL */,IR(0, 0),IR(1, 0),IR(193, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6216,IR(0, 0),IR(17012, 26)/* FloatConversionsFToSINTEL */,IR(0, 0),IR(1, 0),IR(193, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6220,IR(0, 0),IR(17038, 28)/* SubgroupBufferPrefetchINTEL */,IR(0, 0),IR(1, 0),IR(194, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6226,IR(0, 0),IR(17066, 22)/* BFloat16ArithmeticEXT */,IR(0, 0),IR(92, 1),IR(195, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6228,IR(0, 0),IR(17088, 23)/* Subgroup2DBlockIOINTEL */,IR(0, 0),IR(1, 0),IR(196, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6229,IR(0, 0),IR(17111, 30)/* Subgroup2DBlockTransformINTEL */,IR(0, 0),IR(116, 1),IR(196, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6230,IR(0, 0),IR(17141, 30)/* Subgroup2DBlockTransposeINTEL */,IR(0, 0),IR(116, 1),IR(196, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6236,IR(0, 0),IR(17171, 38)/* SubgroupMatrixMultiplyAccumulateINTEL */,IR(0, 0),IR(1, 0),IR(197, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6241,IR(0, 0),IR(17209, 28)/* TernaryBitwiseFunctionINTEL */,IR(0, 0),IR(1, 0),IR(198, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6243,IR(0, 0),IR(17237, 32)/* UntypedVariableLengthArrayINTEL */,IR(0, 0),IR(117, 2),IR(124, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6245,IR(0, 0),IR(17269, 21)/* SpecConditionalINTEL */,IR(0, 0),IR(1, 0),IR(199, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6246,IR(0, 0),IR(17290, 22)/* FunctionVariantsINTEL */,IR(0, 0),IR(119, 1),IR(199, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6255,IR(0, 0),IR(17312, 23)/* AtomicBFloat16AddINTEL */,IR(0, 0),IR(92, 1),IR(200, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6256,IR(0, 0),IR(17335, 26)/* AtomicBFloat16MinMaxINTEL */,IR(0, 0),IR(92, 1),IR(200, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6257,IR(0, 0),IR(17361, 18)/* PredicatedIOINTEL */,IR(0, 0),IR(1, 0),IR(201, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6260,IR(0, 0),IR(17379, 32)/* AtomicInt16CompareExchangeINTEL */,IR(0, 0),IR(120, 1),IR(200, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6261,IR(0, 0),IR(17411, 18)/* Int16AtomicsINTEL */,IR(0, 0),IR(121, 1),IR(200, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6262,IR(0, 0),IR(17429, 29)/* AtomicBFloat16LoadStoreINTEL */,IR(0, 0),IR(92, 1),IR(200, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6265,IR(0, 0),IR(17458, 23)/* RoundedDivideSqrtINTEL */,IR(0, 0),IR(1, 0),IR(202, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6266,IR(0, 0),IR(17481, 11)/* PauseINTEL */,IR(0, 0),IR(1, 0),IR(203, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6400,IR(0, 0),IR(17492, 26)/* GroupUniformArithmeticKHR */,IR(0, 0),IR(1, 0),IR(204, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6425,IR(0, 0),IR(17518, 27)/* TensorFloat32RoundingINTEL */,IR(0, 0),IR(1, 0),IR(205, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6427,IR(0, 0),IR(17545, 25)/* MaskedGatherScatterINTEL */,IR(0, 0),IR(1, 0),IR(206, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6441,IR(0, 0),IR(17570, 19)/* CacheControlsINTEL */,IR(0, 0),IR(1, 0),IR(207, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6460,IR(0, 0),IR(17589, 20)/* RegisterLimitsINTEL */,IR(0, 0),IR(1, 0),IR(208, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6528,IR(0, 0),IR(17609, 20)/* BindlessImagesINTEL */,IR(0, 0),IR(1, 0),IR(209, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6912,IR(0, 0),IR(17629, 33)/* DotProductFloat16AccFloat32VALVE */,IR(0, 0),IR(122, 1),IR(210, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6913,IR(0, 0),IR(17662, 33)/* DotProductFloat16AccFloat16VALVE */,IR(0, 0),IR(122, 1),IR(210, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6914,IR(0, 0),IR(17695, 27)/* DotProductBFloat16AccVALVE */,IR(0, 0),IR(92, 1),IR(210, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6915,IR(0, 0),IR(17722, 32)/* DotProductFloat8AccFloat32VALVE */,IR(0, 0),IR(123, 1),IR(210, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {7041,IR(0, 0),IR(17754, 17)/* IntrinsicSAMSUNG */,IR(0, 0),IR(1, 0),IR(211, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {0,IR(0, 0),IR(17771, 12)/* Unspecified */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {1,IR(0, 0),IR(17783, 8)/* Address */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {2,IR(0, 0),IR(17791, 8)/* Boolean */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {3,IR(0, 0),IR(17799, 6)/* Float */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {4,IR(0, 0),IR(17805, 7)/* Signed */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {5,IR(0, 0),IR(17812, 11)/* SignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {6,IR(0, 0),IR(17823, 9)/* Unsigned */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {7,IR(0, 0),IR(17832, 13)/* UnsignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {0,IR(0, 0),IR(17845, 6)/* Class */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {1,IR(0, 0),IR(17851, 10)/* Structure */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {2,IR(0, 0),IR(17861, 6)/* Union */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {0,IR(0, 0),IR(17867, 15)/* ImportedModule */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY
  {1,IR(0, 0),IR(17882, 20)/* ImportedDeclaration */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {1,IR(0, 0),IR(17907, 16)/* FlagIsProtected */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {2,IR(0, 0),IR(17923, 14)/* FlagIsPrivate */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {3,IR(0, 0),IR(17937, 13)/* FlagIsPublic */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {4,IR(0, 0),IR(17950, 12)/* FlagIsLocal */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {8,IR(0, 0),IR(17962, 17)/* FlagIsDefinition */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {16,IR(0, 0),IR(17979, 12)/* FlagFwdDecl */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {32,IR(0, 0),IR(17991, 15)/* FlagArtificial */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {64,IR(0, 0),IR(18006, 13)/* FlagExplicit */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {128,IR(0, 0),IR(18019, 15)/* FlagPrototyped */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {256,IR(0, 0),IR(18034, 18)/* FlagObjectPointer */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {512,IR(0, 0),IR(18052, 17)/* FlagStaticMember */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {1024,IR(0, 0),IR(18069, 21)/* FlagIndirectVariable */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {2048,IR(0, 0),IR(18090, 20)/* FlagLValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {4096,IR(0, 0),IR(18110, 20)/* FlagRValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {8192,IR(0, 0),IR(18130, 16)/* FlagIsOptimized */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {16384,IR(0, 0),IR(18146, 16)/* FlagIsEnumClass */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {32768,IR(0, 0),IR(18162, 20)/* FlagTypePassByValue */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {65536,IR(0, 0),IR(18182, 24)/* FlagTypePassByReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {0,IR(0, 0),IR(18206, 6)/* Deref */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {1,IR(0, 0),IR(18212, 5)/* Plus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {2,IR(0, 0),IR(18217, 6)/* Minus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {3,IR(0, 1),IR(18256, 11)/* PlusUconst */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {4,IR(1, 2),IR(18267, 9)/* BitPiece */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {5,IR(0, 0),IR(18276, 5)/* Swap */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {6,IR(0, 0),IR(18281, 7)/* Xderef */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {7,IR(0, 0),IR(18288, 11)/* StackValue */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {8,IR(0, 1),IR(18299, 7)/* Constu */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {9,IR(1, 2),IR(18306, 9)/* Fragment */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {0,IR(0, 0),IR(18315, 10)/* ConstType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {1,IR(0, 0),IR(18325, 13)/* VolatileType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {2,IR(0, 0),IR(18338, 13)/* RestrictType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {3,IR(0, 0),IR(18351, 11)/* AtomicType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {0,IR(0, 0),IR(18362, 11)/* Float16EXT */,IR(78, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {1,IR(0, 0),IR(18383, 11)/* Float32EXT */,IR(79, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {2,IR(0, 0),IR(18404, 11)/* Float64EXT */,IR(80, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {3,IR(0, 0),IR(18425, 14)/* SignedInt8EXT */,IR(81, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {4,IR(0, 0),IR(18452, 15)/* SignedInt16EXT */,IR(82, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {5,IR(0, 0),IR(18481, 15)/* SignedInt32EXT */,IR(83, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {6,IR(0, 0),IR(18510, 15)/* SignedInt64EXT */,IR(84, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {7,IR(0, 0),IR(18539, 16)/* UnsignedInt8EXT */,IR(85, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {8,IR(0, 0),IR(18570, 17)/* UnsignedInt16EXT */,IR(86, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {9,IR(0, 0),IR(18603, 17)/* UnsignedInt32EXT */,IR(87, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {10,IR(0, 0),IR(18636, 17)/* UnsignedInt64EXT */,IR(88, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {1000491000,IR(0, 0),IR(18669, 20)/* SignedInt8PackedEXT */,IR(89, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {1000491001,IR(0, 0),IR(18708, 22)/* UnsignedInt8PackedEXT */,IR(90, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {1000491002,IR(0, 0),IR(18751, 13)/* FloatE4M3EXT */,IR(91, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {1000491003,IR(0, 0),IR(18776, 13)/* FloatE5M2EXT */,IR(92, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {0,IR(0, 0),IR(18801, 12)/* RowMajorKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {1,IR(0, 0),IR(18813, 15)/* ColumnMajorKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {4202,IR(0, 0),IR(18828, 25)/* RowBlockedInterleavedARM */,IR(0, 0),IR(124, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {4203,IR(0, 0),IR(18853, 28)/* ColumnBlockedInterleavedARM */,IR(0, 0),IR(124, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {0,IR(0, 0),IR(18881, 8)/* NoneKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {1,IR(0, 0),IR(18889, 27)/* MatrixASignedComponentsKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {2,IR(0, 0),IR(18916, 27)/* MatrixBSignedComponentsKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {4,IR(0, 0),IR(18943, 27)/* MatrixCSignedComponentsKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {8,IR(0, 0),IR(18970, 32)/* MatrixResultSignedComponentsKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {16,IR(0, 0),IR(19002, 26)/* SaturatingAccumulationKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {1,IR(0, 0),IR(19028, 4)/* Row */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {2,IR(0, 0),IR(19032, 7)/* Column */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {4,IR(0, 0),IR(19039, 4)/* 2x2 */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {0,IR(0, 0),IR(19043, 11)/* MatrixAKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {1,IR(0, 0),IR(19054, 11)/* MatrixBKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {2,IR(0, 0),IR(19065, 21)/* MatrixAccumulatorKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {0,IR(0, 0),IR(19086, 12)/* RowMajorEXT */,IR(93, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {1,IR(0, 0),IR(19109, 15)/* ColumnMajorEXT */,IR(94, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {2,IR(0, 0),IR(19138, 22)/* InferencingOptimalEXT */,IR(95, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {3,IR(0, 0),IR(19181, 19)/* TrainingOptimalEXT */,IR(96, 1),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {0,IR(0, 0),IR(17771, 12)/* Unspecified */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {1,IR(0, 0),IR(17783, 8)/* Address */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {2,IR(0, 0),IR(17791, 8)/* Boolean */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {4,IR(0, 0),IR(17799, 6)/* Float */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {5,IR(0, 0),IR(17805, 7)/* Signed */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {6,IR(0, 0),IR(17812, 11)/* SignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {7,IR(0, 0),IR(17823, 9)/* Unsigned */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {8,IR(0, 0),IR(17832, 13)/* UnsignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {0,IR(0, 0),IR(17845, 6)/* Class */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {1,IR(0, 0),IR(17851, 10)/* Structure */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {2,IR(0, 0),IR(17861, 6)/* Union */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {1,IR(0, 0),IR(17907, 16)/* FlagIsProtected */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {2,IR(0, 0),IR(17923, 14)/* FlagIsPrivate */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {3,IR(0, 0),IR(17937, 13)/* FlagIsPublic */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {4,IR(0, 0),IR(17950, 12)/* FlagIsLocal */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {8,IR(0, 0),IR(17962, 17)/* FlagIsDefinition */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {16,IR(0, 0),IR(17979, 12)/* FlagFwdDecl */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {32,IR(0, 0),IR(17991, 15)/* FlagArtificial */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {64,IR(0, 0),IR(18006, 13)/* FlagExplicit */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {128,IR(0, 0),IR(18019, 15)/* FlagPrototyped */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {256,IR(0, 0),IR(18034, 18)/* FlagObjectPointer */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {512,IR(0, 0),IR(18052, 17)/* FlagStaticMember */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {1024,IR(0, 0),IR(18069, 21)/* FlagIndirectVariable */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {2048,IR(0, 0),IR(18090, 20)/* FlagLValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {4096,IR(0, 0),IR(18110, 20)/* FlagRValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {8192,IR(0, 0),IR(18130, 16)/* FlagIsOptimized */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {0,IR(0, 0),IR(18206, 6)/* Deref */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {1,IR(0, 0),IR(18212, 5)/* Plus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {2,IR(0, 0),IR(18217, 6)/* Minus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {3,IR(0, 1),IR(18256, 11)/* PlusUconst */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {4,IR(1, 2),IR(18267, 9)/* BitPiece */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {5,IR(0, 0),IR(18276, 5)/* Swap */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {6,IR(0, 0),IR(18281, 7)/* Xderef */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {7,IR(0, 0),IR(18288, 11)/* StackValue */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {8,IR(0, 1),IR(18299, 7)/* Constu */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {0,IR(0, 0),IR(18315, 10)/* ConstType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {1,IR(0, 0),IR(18325, 13)/* VolatileType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {2,IR(0, 0),IR(18338, 13)/* RestrictType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {0,IR(0, 0),IR(19218, 17)/* RelaxedPrecision */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {1,IR(0, 1),IR(19235, 7)/* SpecId */,IR(0, 0),IR(125, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {2,IR(0, 0),IR(19242, 6)/* Block */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {3,IR(0, 0),IR(19248, 12)/* BufferBlock */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),SPV_SPIRV_VERSION_WORD(1,3)}, // SPV_OPERAND_TYPE_DECORATION
  {4,IR(0, 0),IR(19260, 9)/* RowMajor */,IR(0, 0),IR(69, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5,IR(0, 0),IR(19269, 9)/* ColMajor */,IR(0, 0),IR(69, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6,IR(0, 1),IR(19278, 12)/* ArrayStride */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {7,IR(0, 1),IR(19290, 13)/* MatrixStride */,IR(0, 0),IR(69, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {8,IR(0, 0),IR(19303, 11)/* GLSLShared */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {9,IR(0, 0),IR(19314, 11)/* GLSLPacked */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {10,IR(0, 0),IR(19325, 8)/* CPacked */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {11,IR(3, 1),IR(19359, 8)/* BuiltIn */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {13,IR(0, 0),IR(19367, 14)/* NoPerspective */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {14,IR(0, 0),IR(19381, 5)/* Flat */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {15,IR(0, 0),IR(19386, 6)/* Patch */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {16,IR(0, 0),IR(19392, 9)/* Centroid */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {17,IR(0, 0),IR(19401, 7)/* Sample */,IR(0, 0),IR(25, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {18,IR(0, 0),IR(19408, 10)/* Invariant */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {19,IR(0, 0),IR(19418, 9)/* Restrict */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {20,IR(0, 0),IR(19427, 8)/* Aliased */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {21,IR(0, 0),IR(19435, 9)/* Volatile */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {22,IR(0, 0),IR(19444, 9)/* Constant */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {23,IR(0, 0),IR(19453, 9)/* Coherent */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {24,IR(0, 0),IR(19462, 12)/* NonWritable */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {25,IR(0, 0),IR(19474, 12)/* NonReadable */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {26,IR(0, 0),IR(19486, 8)/* Uniform */,IR(0, 0),IR(127, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {27,IR(4, 1),IR(19520, 10)/* UniformId */,IR(0, 0),IR(127, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {28,IR(0, 0),IR(19530, 20)/* SaturatedConversion */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {29,IR(0, 1),IR(19550, 7)/* Stream */,IR(0, 0),IR(129, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {30,IR(0, 1),IR(19557, 9)/* Location */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {31,IR(0, 1),IR(19566, 10)/* Component */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {32,IR(0, 1),IR(19576, 6)/* Index */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {33,IR(0, 1),IR(19582, 8)/* Binding */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {34,IR(0, 1),IR(19590, 14)/* DescriptorSet */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {35,IR(0, 1),IR(19604, 7)/* Offset */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {36,IR(0, 1),IR(19611, 10)/* XfbBuffer */,IR(0, 0),IR(130, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {37,IR(0, 1),IR(19621, 10)/* XfbStride */,IR(0, 0),IR(130, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {38,IR(5, 1),IR(19677, 14)/* FuncParamAttr */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {39,IR(6, 1),IR(19725, 15)/* FPRoundingMode */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {40,IR(7, 1),IR(19775, 15)/* FPFastMathMode */,IR(0, 0),IR(131, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {41,IR(8, 2),IR(19852, 18)/* LinkageAttributes */,IR(0, 0),IR(96, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {42,IR(0, 0),IR(19870, 14)/* NoContraction */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {43,IR(0, 1),IR(19884, 21)/* InputAttachmentIndex */,IR(0, 0),IR(101, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {44,IR(0, 1),IR(19905, 10)/* Alignment */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {45,IR(0, 1),IR(19915, 14)/* MaxByteOffset */,IR(0, 0),IR(1, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {46,IR(10, 1),IR(19949, 12)/* AlignmentId */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,2),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {47,IR(10, 1),IR(19961, 16)/* MaxByteOffsetId */,IR(0, 0),IR(1, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,2),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4216,IR(0, 0),IR(19977, 44)/* SaturatedToLargestFloat8NormalConversionEXT */,IR(0, 0),IR(123, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4469,IR(0, 0),IR(20021, 13)/* NoSignedWrap */,IR(0, 0),IR(1, 0),IR(212, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4470,IR(0, 0),IR(20034, 15)/* NoUnsignedWrap */,IR(0, 0),IR(1, 0),IR(212, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4487,IR(0, 0),IR(20049, 18)/* WeightTextureQCOM */,IR(0, 0),IR(1, 0),IR(53, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4488,IR(0, 0),IR(20067, 22)/* BlockMatchTextureQCOM */,IR(0, 0),IR(1, 0),IR(53, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4499,IR(0, 0),IR(20089, 22)/* BlockMatchSamplerQCOM */,IR(0, 0),IR(1, 0),IR(56, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4999,IR(0, 0),IR(20111, 18)/* ExplicitInterpAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5019,IR(10, 1),IR(20129, 32)/* NodeSharesPayloadLimitsWithAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5020,IR(10, 1),IR(20161, 20)/* NodeMaxPayloadsAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5078,IR(0, 0),IR(20181, 23)/* TrackFinishWritingAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5091,IR(10, 1),IR(20204, 20)/* PayloadNodeNameAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5098,IR(10, 1),IR(20224, 25)/* PayloadNodeBaseIndexAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5099,IR(0, 0),IR(20249, 27)/* PayloadNodeSparseArrayAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5100,IR(10, 1),IR(20276, 25)/* PayloadNodeArraySizeAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5105,IR(0, 0),IR(20301, 28)/* PayloadDispatchIndirectAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5124,IR(10, 1),IR(20329, 17)/* ArrayStrideIdEXT */,IR(0, 0),IR(44, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5125,IR(10, 1),IR(20346, 12)/* OffsetIdEXT */,IR(0, 0),IR(44, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5145,IR(0, 0),IR(20358, 14)/* UTFEncodedKHR */,IR(0, 0),IR(133, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5248,IR(0, 0),IR(20372, 19)/* OverrideCoverageNV */,IR(0, 0),IR(134, 1),IR(78, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5250,IR(0, 0),IR(20391, 14)/* PassthroughNV */,IR(0, 0),IR(135, 1),IR(79, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5252,IR(0, 0),IR(20405, 19)/* ViewportRelativeNV */,IR(0, 0),IR(100, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5256,IR(0, 1),IR(20424, 28)/* SecondaryViewportRelativeNV */,IR(0, 0),IR(48, 1),IR(14, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5271,IR(0, 0),IR(20452, 16)/* PerPrimitiveEXT */,IR(97, 1),IR(136, 2),IR(213, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5272,IR(0, 0),IR(20483, 10)/* PerViewNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5273,IR(0, 0),IR(20493, 10)/* PerTaskNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5285,IR(0, 0),IR(20503, 13)/* PerVertexKHR */,IR(98, 1),IR(53, 1),IR(19, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5300,IR(0, 0),IR(20528, 11)/* NonUniform */,IR(99, 1),IR(103, 1),IR(89, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5355,IR(0, 0),IR(20553, 16)/* RestrictPointer */,IR(100, 1),IR(2, 1),IR(0, 2),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5356,IR(0, 0),IR(20588, 15)/* AliasedPointer */,IR(101, 1),IR(2, 1),IR(0, 2),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5358,IR(0, 1),IR(20621, 15)/* MemberOffsetNV */,IR(0, 0),IR(138, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5386,IR(0, 0),IR(20636, 30)/* HitObjectShaderRecordBufferNV */,IR(0, 0),IR(139, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5389,IR(0, 0),IR(20666, 31)/* HitObjectShaderRecordBufferEXT */,IR(0, 0),IR(140, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5397,IR(0, 1),IR(20697, 7)/* BankNV */,IR(0, 0),IR(138, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5398,IR(0, 0),IR(20704, 18)/* BindlessSamplerNV */,IR(0, 0),IR(141, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5399,IR(0, 0),IR(20722, 16)/* BindlessImageNV */,IR(0, 0),IR(141, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5400,IR(0, 0),IR(20738, 15)/* BoundSamplerNV */,IR(0, 0),IR(141, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5401,IR(0, 0),IR(20753, 13)/* BoundImageNV */,IR(0, 0),IR(141, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5440,IR(0, 0),IR(20766, 30)/* CooperativeMatrixTransposeEXT */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5599,IR(0, 1),IR(20796, 14)/* SIMTCallINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5602,IR(0, 0),IR(20810, 26)/* ReferencedIndirectlyINTEL */,IR(0, 0),IR(144, 1),IR(118, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5607,IR(11, 1),IR(20836, 13)/* ClobberINTEL */,IR(0, 0),IR(145, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5608,IR(0, 0),IR(20849, 17)/* SideEffectsINTEL */,IR(0, 0),IR(145, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5624,IR(0, 0),IR(20866, 27)/* VectorComputeVariableINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5625,IR(0, 1),IR(20893, 21)/* FuncParamIOKindINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5626,IR(0, 0),IR(20914, 27)/* VectorComputeFunctionINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5627,IR(0, 0),IR(20941, 15)/* StackCallINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5628,IR(0, 1),IR(20956, 26)/* GlobalVariableOffsetINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5634,IR(10, 1),IR(20982, 14)/* CounterBuffer */,IR(102, 1),IR(1, 0),IR(215, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5635,IR(11, 1),IR(21020, 13)/* UserSemantic */,IR(103, 1),IR(1, 0),IR(215, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5636,IR(11, 1),IR(21052, 15)/* UserTypeGOOGLE */,IR(0, 0),IR(1, 0),IR(216, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5822,IR(12, 2),IR(21067, 26)/* FunctionRoundingModeINTEL */,IR(0, 0),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5823,IR(14, 2),IR(21124, 24)/* FunctionDenormModeINTEL */,IR(0, 0),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5825,IR(0, 0),IR(21148, 15)/* RegisterALTERA */,IR(104, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5826,IR(11, 1),IR(21177, 13)/* MemoryALTERA */,IR(105, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5827,IR(0, 1),IR(21202, 15)/* NumbanksALTERA */,IR(106, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5828,IR(0, 1),IR(21231, 16)/* BankwidthALTERA */,IR(107, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5829,IR(0, 1),IR(21262, 23)/* MaxPrivateCopiesALTERA */,IR(108, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5830,IR(0, 0),IR(21307, 17)/* SinglepumpALTERA */,IR(109, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5831,IR(0, 0),IR(21340, 17)/* DoublepumpALTERA */,IR(110, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5832,IR(0, 1),IR(21373, 20)/* MaxReplicatesALTERA */,IR(111, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5833,IR(0, 0),IR(21412, 21)/* SimpleDualPortALTERA */,IR(112, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5834,IR(16, 2),IR(21453, 12)/* MergeALTERA */,IR(113, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5835,IR(18, 1),IR(21518, 15)/* BankBitsALTERA */,IR(114, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5836,IR(0, 1),IR(21547, 21)/* ForcePow2DepthALTERA */,IR(115, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5883,IR(0, 1),IR(21588, 17)/* StridesizeALTERA */,IR(116, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5884,IR(0, 1),IR(21621, 15)/* WordsizeALTERA */,IR(117, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5885,IR(0, 0),IR(21650, 19)/* TrueDualPortALTERA */,IR(118, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5899,IR(0, 0),IR(21687, 20)/* BurstCoalesceALTERA */,IR(119, 1),IR(148, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5900,IR(0, 1),IR(21726, 16)/* CacheSizeALTERA */,IR(120, 1),IR(148, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5901,IR(0, 0),IR(21757, 29)/* DontStaticallyCoalesceALTERA */,IR(121, 1),IR(148, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5902,IR(0, 1),IR(21814, 15)/* PrefetchALTERA */,IR(122, 1),IR(148, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5905,IR(0, 0),IR(21843, 18)/* StallEnableALTERA */,IR(123, 1),IR(114, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5907,IR(0, 0),IR(21878, 26)/* FuseLoopsInFunctionALTERA */,IR(124, 1),IR(149, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5909,IR(1, 2),IR(21929, 20)/* MathOpDSPModeALTERA */,IR(125, 1),IR(150, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5914,IR(10, 1),IR(21968, 16)/* AliasScopeINTEL */,IR(0, 0),IR(151, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5915,IR(10, 1),IR(21984, 13)/* NoAliasINTEL */,IR(0, 0),IR(151, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5917,IR(0, 1),IR(21997, 25)/* InitiationIntervalALTERA */,IR(126, 1),IR(152, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5918,IR(0, 1),IR(22046, 21)/* MaxConcurrencyALTERA */,IR(127, 1),IR(152, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5919,IR(0, 1),IR(22087, 21)/* PipelineEnableALTERA */,IR(128, 1),IR(152, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5921,IR(0, 1),IR(22128, 21)/* BufferLocationALTERA */,IR(129, 1),IR(153, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5944,IR(0, 1),IR(22169, 20)/* IOPipeStorageALTERA */,IR(130, 1),IR(154, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6080,IR(19, 2),IR(22242, 31)/* FunctionFloatingPointModeINTEL */,IR(0, 0),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6085,IR(0, 0),IR(22273, 25)/* SingleElementVectorINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6087,IR(0, 0),IR(22298, 35)/* VectorComputeCallableFunctionINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6140,IR(0, 0),IR(22333, 18)/* MediaBlockIOINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6151,IR(0, 0),IR(22351, 16)/* StallFreeALTERA */,IR(131, 1),IR(155, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6170,IR(21, 1),IR(22413, 26)/* FPMaxErrorDecorationINTEL */,IR(0, 0),IR(156, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6172,IR(0, 1),IR(22439, 26)/* LatencyControlLabelALTERA */,IR(132, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6173,IR(22, 3),IR(22490, 31)/* LatencyControlConstraintALTERA */,IR(133, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6175,IR(0, 0),IR(22551, 28)/* ConduitKernelArgumentALTERA */,IR(134, 1),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6176,IR(0, 0),IR(22606, 32)/* RegisterMapKernelArgumentALTERA */,IR(135, 1),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6177,IR(0, 1),IR(22669, 34)/* MMHostInterfaceAddressWidthALTERA */,IR(136, 1),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6178,IR(0, 1),IR(22736, 31)/* MMHostInterfaceDataWidthALTERA */,IR(137, 1),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6179,IR(0, 1),IR(22797, 29)/* MMHostInterfaceLatencyALTERA */,IR(138, 1),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6180,IR(25, 1),IR(22888, 35)/* MMHostInterfaceReadWriteModeALTERA */,IR(139, 1),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6181,IR(0, 1),IR(22957, 30)/* MMHostInterfaceMaxBurstALTERA */,IR(140, 1),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6182,IR(0, 1),IR(23016, 33)/* MMHostInterfaceWaitRequestALTERA */,IR(141, 1),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6183,IR(0, 0),IR(23081, 27)/* StableKernelArgumentALTERA */,IR(142, 1),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6188,IR(26, 2),IR(23173, 16)/* HostAccessINTEL */,IR(0, 0),IR(159, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6190,IR(28, 1),IR(23236, 15)/* InitModeALTERA */,IR(143, 1),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6191,IR(0, 1),IR(23265, 29)/* ImplementInRegisterMapALTERA */,IR(144, 1),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6247,IR(10, 1),IR(23322, 17)/* ConditionalINTEL */,IR(0, 0),IR(119, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6442,IR(29, 2),IR(23375, 22)/* CacheControlLoadINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6443,IR(31, 2),IR(23434, 23)/* CacheControlStoreINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {7040,IR(0, 1),IR(17754, 17)/* IntrinsicSAMSUNG */,IR(0, 0),IR(162, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {0,IR(0, 0),IR(23457, 3)/* 1D */,IR(0, 0),IR(75, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {1,IR(0, 0),IR(23460, 3)/* 2D */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {2,IR(0, 0),IR(23463, 3)/* 3D */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {3,IR(0, 0),IR(23466, 5)/* Cube */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {4,IR(0, 0),IR(23471, 5)/* Rect */,IR(0, 0),IR(74, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {5,IR(0, 0),IR(23476, 7)/* Buffer */,IR(0, 0),IR(76, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {6,IR(0, 0),IR(23483, 12)/* SubpassData */,IR(0, 0),IR(101, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {4173,IR(0, 0),IR(23495, 17)/* TileImageDataEXT */,IR(0, 0),IR(163, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {0,IR(0, 1),IR(23512, 12)/* Invocations */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {1,IR(0, 0),IR(23524, 13)/* SpacingEqual */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {2,IR(0, 0),IR(23537, 22)/* SpacingFractionalEven */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {3,IR(0, 0),IR(23559, 21)/* SpacingFractionalOdd */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4,IR(0, 0),IR(23580, 14)/* VertexOrderCw */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5,IR(0, 0),IR(23594, 15)/* VertexOrderCcw */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6,IR(0, 0),IR(23609, 19)/* PixelCenterInteger */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {7,IR(0, 0),IR(23628, 16)/* OriginUpperLeft */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {8,IR(0, 0),IR(23644, 16)/* OriginLowerLeft */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {9,IR(0, 0),IR(23660, 19)/* EarlyFragmentTests */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {10,IR(0, 0),IR(23679, 10)/* PointMode */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {11,IR(0, 0),IR(23689, 4)/* Xfb */,IR(0, 0),IR(130, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {12,IR(0, 0),IR(23693, 15)/* DepthReplacing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {14,IR(0, 0),IR(23708, 13)/* DepthGreater */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {15,IR(0, 0),IR(23721, 10)/* DepthLess */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {16,IR(0, 0),IR(23731, 15)/* DepthUnchanged */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {17,IR(22, 3),IR(23746, 10)/* LocalSize */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {18,IR(22, 3),IR(23756, 14)/* LocalSizeHint */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {19,IR(0, 0),IR(23770, 12)/* InputPoints */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {20,IR(0, 0),IR(23782, 11)/* InputLines */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {21,IR(0, 0),IR(23793, 20)/* InputLinesAdjacency */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {22,IR(0, 0),IR(23813, 10)/* Triangles */,IR(0, 0),IR(12, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {23,IR(0, 0),IR(23823, 24)/* InputTrianglesAdjacency */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {24,IR(0, 0),IR(23847, 6)/* Quads */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {25,IR(0, 0),IR(23853, 9)/* Isolines */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {26,IR(0, 1),IR(23862, 15)/* OutputVertices */,IR(0, 0),IR(164, 4),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {27,IR(0, 0),IR(23877, 13)/* OutputPoints */,IR(0, 0),IR(168, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {28,IR(0, 0),IR(23890, 16)/* OutputLineStrip */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {29,IR(0, 0),IR(23906, 20)/* OutputTriangleStrip */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {30,IR(0, 1),IR(23926, 12)/* VecTypeHint */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {31,IR(0, 0),IR(23938, 15)/* ContractionOff */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {33,IR(0, 0),IR(23953, 12)/* Initializer */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {34,IR(0, 0),IR(23965, 10)/* Finalizer */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {35,IR(0, 1),IR(7106, 13)/* SubgroupSize */,IR(0, 0),IR(171, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {36,IR(0, 1),IR(23975, 22)/* SubgroupsPerWorkgroup */,IR(0, 0),IR(171, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {37,IR(10, 1),IR(23997, 24)/* SubgroupsPerWorkgroupId */,IR(0, 0),IR(171, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,2),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {38,IR(33, 3),IR(24021, 12)/* LocalSizeId */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,2),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {39,IR(33, 3),IR(24033, 16)/* LocalSizeHintId */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,2),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4169,IR(0, 0),IR(24049, 34)/* NonCoherentColorAttachmentReadEXT */,IR(0, 0),IR(163, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4170,IR(0, 0),IR(24083, 34)/* NonCoherentDepthAttachmentReadEXT */,IR(0, 0),IR(172, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4171,IR(0, 0),IR(24117, 36)/* NonCoherentStencilAttachmentReadEXT */,IR(0, 0),IR(173, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4421,IR(0, 0),IR(24153, 30)/* SubgroupUniformControlFlowKHR */,IR(0, 0),IR(3, 1),IR(217, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4446,IR(0, 0),IR(24183, 18)/* PostDepthCoverage */,IR(0, 0),IR(174, 1),IR(46, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4459,IR(0, 1),IR(11567, 15)/* DenormPreserve */,IR(0, 0),IR(175, 1),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4460,IR(0, 1),IR(11582, 18)/* DenormFlushToZero */,IR(0, 0),IR(176, 1),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4461,IR(0, 1),IR(11600, 25)/* SignedZeroInfNanPreserve */,IR(0, 0),IR(177, 1),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4462,IR(0, 1),IR(11625, 16)/* RoundingModeRTE */,IR(0, 0),IR(178, 1),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4463,IR(0, 1),IR(11641, 16)/* RoundingModeRTZ */,IR(0, 0),IR(179, 1),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4489,IR(0, 0),IR(24201, 34)/* NonCoherentTileAttachmentReadQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4490,IR(22, 3),IR(24235, 20)/* TileShadingRateQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4507,IR(0, 0),IR(24255, 21)/* SubgroupSizeHalfQCOM */,IR(0, 0),IR(180, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4508,IR(0, 0),IR(24276, 21)/* SubgroupSizeFullQCOM */,IR(0, 0),IR(180, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5017,IR(0, 0),IR(24297, 29)/* EarlyAndLateFragmentTestsAMD */,IR(0, 0),IR(3, 1),IR(218, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5027,IR(0, 0),IR(24326, 23)/* StencilRefReplacingEXT */,IR(0, 0),IR(42, 1),IR(11, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5069,IR(0, 0),IR(24349, 15)/* CoalescingAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5070,IR(10, 1),IR(24364, 15)/* IsApiEntryAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5071,IR(10, 1),IR(24379, 21)/* MaxNodeRecursionAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5072,IR(33, 3),IR(24400, 24)/* StaticNumWorkgroupsAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5073,IR(10, 1),IR(7999, 16)/* ShaderIndexAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5077,IR(33, 3),IR(24424, 21)/* MaxNumWorkgroupsAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5079,IR(0, 0),IR(24445, 28)/* StencilRefUnchangedFrontAMD */,IR(0, 0),IR(42, 1),IR(219, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5080,IR(0, 0),IR(24473, 26)/* StencilRefGreaterFrontAMD */,IR(0, 0),IR(42, 1),IR(219, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5081,IR(0, 0),IR(24499, 23)/* StencilRefLessFrontAMD */,IR(0, 0),IR(42, 1),IR(219, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5082,IR(0, 0),IR(24522, 27)/* StencilRefUnchangedBackAMD */,IR(0, 0),IR(42, 1),IR(219, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5083,IR(0, 0),IR(24549, 25)/* StencilRefGreaterBackAMD */,IR(0, 0),IR(42, 1),IR(219, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5084,IR(0, 0),IR(24574, 22)/* StencilRefLessBackAMD */,IR(0, 0),IR(42, 1),IR(219, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5088,IR(0, 0),IR(24596, 19)/* QuadDerivativesKHR */,IR(0, 0),IR(181, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5089,IR(0, 0),IR(24615, 20)/* RequireFullQuadsKHR */,IR(0, 0),IR(181, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5102,IR(36, 2),IR(24635, 20)/* SharesInputWithAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5157,IR(0, 0),IR(24655, 20)/* ArithmeticPoisonKHR */,IR(0, 0),IR(182, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5269,IR(0, 0),IR(24675, 15)/* OutputLinesEXT */,IR(145, 1),IR(136, 2),IR(213, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5270,IR(0, 1),IR(24704, 20)/* OutputPrimitivesEXT */,IR(146, 1),IR(136, 2),IR(213, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5289,IR(0, 0),IR(24743, 24)/* DerivativeGroupQuadsKHR */,IR(147, 1),IR(183, 1),IR(85, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5290,IR(0, 0),IR(24790, 25)/* DerivativeGroupLinearKHR */,IR(148, 1),IR(184, 1),IR(85, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5298,IR(0, 0),IR(24839, 19)/* OutputTrianglesEXT */,IR(149, 1),IR(136, 2),IR(213, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5366,IR(0, 0),IR(24876, 25)/* PixelInterlockOrderedEXT */,IR(0, 0),IR(185, 1),IR(93, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5367,IR(0, 0),IR(24901, 27)/* PixelInterlockUnorderedEXT */,IR(0, 0),IR(185, 1),IR(93, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5368,IR(0, 0),IR(24928, 26)/* SampleInterlockOrderedEXT */,IR(0, 0),IR(186, 1),IR(93, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5369,IR(0, 0),IR(24954, 28)/* SampleInterlockUnorderedEXT */,IR(0, 0),IR(186, 1),IR(93, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5370,IR(0, 0),IR(24982, 31)/* ShadingRateInterlockOrderedEXT */,IR(0, 0),IR(187, 1),IR(93, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5371,IR(0, 0),IR(25013, 33)/* ShadingRateInterlockUnorderedEXT */,IR(0, 0),IR(187, 1),IR(93, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5427,IR(0, 0),IR(14138, 23)/* Shader64BitIndexingEXT */,IR(0, 0),IR(188, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5618,IR(0, 1),IR(25046, 27)/* SharedLocalMemorySizeINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5620,IR(0, 1),IR(25073, 21)/* RoundingModeRTPINTEL */,IR(0, 0),IR(189, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5621,IR(0, 1),IR(25094, 21)/* RoundingModeRTNINTEL */,IR(0, 0),IR(189, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5622,IR(0, 1),IR(25115, 26)/* FloatingPointModeALTINTEL */,IR(0, 0),IR(189, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5623,IR(0, 1),IR(25141, 27)/* FloatingPointModeIEEEINTEL */,IR(0, 0),IR(189, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5893,IR(22, 3),IR(25168, 22)/* MaxWorkgroupSizeINTEL */,IR(0, 0),IR(190, 1),IR(135, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5894,IR(0, 1),IR(25190, 16)/* MaxWorkDimINTEL */,IR(0, 0),IR(190, 1),IR(135, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5895,IR(0, 0),IR(25206, 20)/* NoGlobalOffsetINTEL */,IR(0, 0),IR(190, 1),IR(135, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5896,IR(0, 1),IR(25226, 22)/* NumSIMDWorkitemsINTEL */,IR(0, 0),IR(115, 1),IR(135, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5903,IR(0, 1),IR(25248, 28)/* SchedulerTargetFmaxMhzINTEL */,IR(0, 0),IR(115, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6023,IR(0, 0),IR(25276, 24)/* MaximallyReconvergesKHR */,IR(0, 0),IR(3, 1),IR(221, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6028,IR(36, 2),IR(25300, 18)/* FPFastMathDefault */,IR(0, 0),IR(191, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6031,IR(10, 1),IR(25318, 21)/* OpacityMicromapIdKHR */,IR(0, 0),IR(192, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6154,IR(0, 1),IR(25339, 24)/* StreamingInterfaceINTEL */,IR(0, 0),IR(115, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6160,IR(0, 1),IR(25363, 26)/* RegisterMapInterfaceINTEL */,IR(0, 0),IR(193, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6417,IR(0, 1),IR(25389, 23)/* NamedBarrierCountINTEL */,IR(0, 0),IR(143, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6461,IR(0, 1),IR(25412, 22)/* MaximumRegistersINTEL */,IR(0, 0),IR(194, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6462,IR(10, 1),IR(25434, 24)/* MaximumRegistersIdINTEL */,IR(0, 0),IR(194, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6463,IR(38, 1),IR(25509, 27)/* NamedMaximumRegistersINTEL */,IR(0, 0),IR(194, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {0,IR(0, 0),IR(25536, 7)/* Vertex */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {1,IR(0, 0),IR(25543, 20)/* TessellationControl */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {2,IR(0, 0),IR(25563, 23)/* TessellationEvaluation */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {3,IR(0, 0),IR(6587, 9)/* Geometry */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {4,IR(0, 0),IR(18306, 9)/* Fragment */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5,IR(0, 0),IR(25586, 10)/* GLCompute */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {6,IR(0, 0),IR(6278, 7)/* Kernel */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5267,IR(0, 0),IR(25596, 7)/* TaskNV */,IR(0, 0),IR(52, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5268,IR(0, 0),IR(25603, 7)/* MeshNV */,IR(0, 0),IR(52, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5313,IR(0, 0),IR(25610, 17)/* RayGenerationKHR */,IR(150, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5314,IR(0, 0),IR(25643, 16)/* IntersectionKHR */,IR(151, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5315,IR(0, 0),IR(25674, 10)/* AnyHitKHR */,IR(152, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5316,IR(0, 0),IR(25693, 14)/* ClosestHitKHR */,IR(153, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5317,IR(0, 0),IR(25720, 8)/* MissKHR */,IR(154, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5318,IR(0, 0),IR(25735, 12)/* CallableKHR */,IR(155, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5364,IR(0, 0),IR(25758, 8)/* TaskEXT */,IR(0, 0),IR(55, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5365,IR(0, 0),IR(25766, 8)/* MeshEXT */,IR(0, 0),IR(55, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {0,IR(0, 0),IR(25774, 9)/* Preserve */,IR(0, 0),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPDENORM_MODE
  {1,IR(0, 0),IR(25783, 12)/* FlushToZero */,IR(0, 0),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPDENORM_MODE
  {0,IR(0, 0),IR(25795, 12)/* BFloat16KHR */,IR(0, 0),IR(92, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4214,IR(0, 0),IR(25807, 14)/* Float8E4M3EXT */,IR(0, 0),IR(123, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4215,IR(0, 0),IR(25821, 14)/* Float8E5M2EXT */,IR(0, 0),IR(123, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4223,IR(0, 0),IR(25835, 14)/* Float6E2M3EXT */,IR(0, 0),IR(195, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4224,IR(0, 0),IR(25849, 14)/* Float6E3M2EXT */,IR(0, 0),IR(195, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4225,IR(0, 0),IR(25863, 14)/* Float4E2M1EXT */,IR(0, 0),IR(196, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4226,IR(0, 0),IR(11062, 22)/* Float8UnsignedE8M0EXT */,IR(0, 0),IR(197, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4227,IR(0, 0),IR(11084, 10)/* MXInt8EXT */,IR(0, 0),IR(198, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {0,IR(0, 0),IR(25877, 5)/* IEEE */,IR(0, 0),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPOPERATION_MODE
  {1,IR(0, 0),IR(25882, 4)/* ALT */,IR(0, 0),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPOPERATION_MODE
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {1,IR(0, 0),IR(25886, 7)/* NotNaN */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {2,IR(0, 0),IR(25893, 7)/* NotInf */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {4,IR(0, 0),IR(25900, 4)/* NSZ */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {8,IR(0, 0),IR(25904, 11)/* AllowRecip */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {16,IR(0, 0),IR(25915, 5)/* Fast */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {65536,IR(0, 0),IR(25920, 14)/* AllowContract */,IR(156, 1),IR(199, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {131072,IR(0, 0),IR(25957, 13)/* AllowReassoc */,IR(157, 1),IR(199, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {262144,IR(0, 0),IR(25988, 15)/* AllowTransform */,IR(0, 0),IR(191, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {0,IR(0, 0),IR(26003, 4)/* RTE */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {1,IR(0, 0),IR(26007, 4)/* RTZ */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {2,IR(0, 0),IR(26011, 4)/* RTP */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {3,IR(0, 0),IR(26015, 4)/* RTN */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {1,IR(0, 0),IR(26019, 16)/* Vertical2Pixels */,IR(0, 0),IR(38, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {2,IR(0, 0),IR(26035, 16)/* Vertical4Pixels */,IR(0, 0),IR(38, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {4,IR(0, 0),IR(26051, 18)/* Horizontal2Pixels */,IR(0, 0),IR(38, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {8,IR(0, 0),IR(26069, 18)/* Horizontal4Pixels */,IR(0, 0),IR(38, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {1,IR(0, 0),IR(26087, 7)/* Inline */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {2,IR(0, 0),IR(26094, 11)/* DontInline */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {4,IR(0, 0),IR(26105, 5)/* Pure */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {8,IR(0, 0),IR(26110, 6)/* Const */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {65536,IR(0, 0),IR(16397, 11)/* OptNoneEXT */,IR(71, 1),IR(201, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {0,IR(0, 0),IR(26116, 5)/* Zext */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {1,IR(0, 0),IR(26121, 5)/* Sext */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {2,IR(0, 0),IR(26126, 6)/* ByVal */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {3,IR(0, 0),IR(26132, 5)/* Sret */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {4,IR(0, 0),IR(26137, 8)/* NoAlias */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {5,IR(0, 0),IR(26145, 10)/* NoCapture */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {6,IR(0, 0),IR(26155, 8)/* NoWrite */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {7,IR(0, 0),IR(26163, 12)/* NoReadWrite */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {5940,IR(0, 0),IR(26175, 21)/* RuntimeAlignedALTERA */,IR(158, 1),IR(202, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {0,IR(0, 0),IR(26216, 14)/* Gather4x1QCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GATHER_MODES
  {1,IR(0, 0),IR(26230, 12)/* GatherDQCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GATHER_MODES
  {2,IR(0, 0),IR(26242, 13)/* GatherH2QCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GATHER_MODES
  {3,IR(0, 0),IR(26255, 13)/* GatherV2QCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GATHER_MODES
  {0,IR(0, 0),IR(26268, 7)/* Reduce */,IR(0, 0),IR(203, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {1,IR(0, 0),IR(26275, 14)/* InclusiveScan */,IR(0, 0),IR(203, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {2,IR(0, 0),IR(26289, 14)/* ExclusiveScan */,IR(0, 0),IR(203, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {3,IR(0, 0),IR(26303, 16)/* ClusteredReduce */,IR(0, 0),IR(206, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {6,IR(0, 0),IR(26319, 21)/* PartitionedReduceEXT */,IR(159, 1),IR(207, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {7,IR(0, 0),IR(26360, 28)/* PartitionedInclusiveScanEXT */,IR(160, 1),IR(207, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {8,IR(0, 0),IR(26415, 28)/* PartitionedExclusiveScanEXT */,IR(161, 1),IR(207, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {0,IR(0, 0),IR(26470, 10)/* NoneINTEL */,IR(0, 0),IR(159, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {1,IR(0, 0),IR(26480, 10)/* ReadINTEL */,IR(0, 0),IR(159, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {2,IR(0, 0),IR(26490, 11)/* WriteINTEL */,IR(0, 0),IR(159, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {3,IR(0, 0),IR(26501, 15)/* ReadWriteINTEL */,IR(0, 0),IR(159, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {1,IR(10, 1),IR(26516, 5)/* Bias */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {2,IR(10, 1),IR(26521, 4)/* Lod */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {4,IR(36, 2),IR(26525, 5)/* Grad */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {8,IR(10, 1),IR(26530, 12)/* ConstOffset */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {16,IR(10, 1),IR(19604, 7)/* Offset */,IR(0, 0),IR(208, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {32,IR(10, 1),IR(26542, 13)/* ConstOffsets */,IR(0, 0),IR(208, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {64,IR(10, 1),IR(19401, 7)/* Sample */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {128,IR(10, 1),IR(10330, 7)/* MinLod */,IR(0, 0),IR(209, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {256,IR(4, 1),IR(26555, 19)/* MakeTexelAvailable */,IR(162, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {512,IR(4, 1),IR(26596, 17)/* MakeTexelVisible */,IR(163, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {1024,IR(0, 0),IR(26633, 16)/* NonPrivateTexel */,IR(164, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {2048,IR(0, 0),IR(26668, 14)/* VolatileTexel */,IR(165, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {4096,IR(0, 0),IR(26699, 11)/* SignExtend */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {8192,IR(0, 0),IR(26710, 11)/* ZeroExtend */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {16384,IR(0, 0),IR(26721, 12)/* Nontemporal */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {65536,IR(10, 1),IR(26733, 8)/* Offsets */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {0,IR(0, 0),IR(26741, 10)/* SnormInt8 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {1,IR(0, 0),IR(26751, 11)/* SnormInt16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {2,IR(0, 0),IR(26762, 10)/* UnormInt8 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {3,IR(0, 0),IR(26772, 11)/* UnormInt16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {4,IR(0, 0),IR(26783, 14)/* UnormShort565 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {5,IR(0, 0),IR(26797, 14)/* UnormShort555 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {6,IR(0, 0),IR(26811, 15)/* UnormInt101010 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {7,IR(0, 0),IR(26826, 11)/* SignedInt8 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {8,IR(0, 0),IR(26837, 12)/* SignedInt16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {9,IR(0, 0),IR(26849, 12)/* SignedInt32 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {10,IR(0, 0),IR(26861, 13)/* UnsignedInt8 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {11,IR(0, 0),IR(26874, 14)/* UnsignedInt16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {12,IR(0, 0),IR(26888, 14)/* UnsignedInt32 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {13,IR(0, 0),IR(26902, 10)/* HalfFloat */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {14,IR(0, 0),IR(17799, 6)/* Float */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {15,IR(0, 0),IR(26912, 11)/* UnormInt24 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {16,IR(0, 0),IR(26923, 17)/* UnormInt101010_2 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {17,IR(0, 0),IR(26940, 16)/* UnormInt10X6EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {19,IR(0, 0),IR(26956, 20)/* UnsignedIntRaw10EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {20,IR(0, 0),IR(26976, 20)/* UnsignedIntRaw12EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {21,IR(0, 0),IR(26996, 20)/* UnormInt2_101010EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {22,IR(0, 0),IR(27016, 19)/* UnsignedInt10X6EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {23,IR(0, 0),IR(27035, 19)/* UnsignedInt12X4EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {24,IR(0, 0),IR(27054, 19)/* UnsignedInt14X2EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {25,IR(0, 0),IR(27073, 16)/* UnormInt12X4EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {26,IR(0, 0),IR(27089, 16)/* UnormInt14X2EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {0,IR(0, 0),IR(27105, 2)/* R */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {1,IR(0, 0),IR(27107, 2)/* A */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {2,IR(0, 0),IR(27109, 3)/* RG */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {3,IR(0, 0),IR(27112, 3)/* RA */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {4,IR(0, 0),IR(27115, 4)/* RGB */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {5,IR(0, 0),IR(27119, 5)/* RGBA */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {6,IR(0, 0),IR(27124, 5)/* BGRA */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {7,IR(0, 0),IR(27129, 5)/* ARGB */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {8,IR(0, 0),IR(27134, 10)/* Intensity */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {9,IR(0, 0),IR(27144, 10)/* Luminance */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {10,IR(0, 0),IR(27154, 3)/* Rx */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {11,IR(0, 0),IR(27157, 4)/* RGx */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {12,IR(0, 0),IR(27161, 5)/* RGBx */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {13,IR(0, 0),IR(27166, 6)/* Depth */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {14,IR(0, 0),IR(27172, 13)/* DepthStencil */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {15,IR(0, 0),IR(27185, 5)/* sRGB */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {16,IR(0, 0),IR(27190, 6)/* sRGBx */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {17,IR(0, 0),IR(27196, 6)/* sRGBA */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {18,IR(0, 0),IR(27202, 6)/* sBGRA */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {19,IR(0, 0),IR(27208, 5)/* ABGR */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {0,IR(0, 0),IR(27213, 28)/* InitOnDeviceReprogramALTERA */,IR(166, 1),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {1,IR(0, 0),IR(27268, 24)/* InitOnDeviceResetALTERA */,IR(167, 1),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {0,IR(0, 0),IR(27315, 7)/* NoWait */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {1,IR(0, 0),IR(27322, 11)/* WaitKernel */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {2,IR(0, 0),IR(27333, 14)/* WaitWorkGroup */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO
  {1,IR(0, 0),IR(27347, 12)/* CmdExecTime */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS
  {1,IR(0, 0),IR(27359, 13)/* MayUsePrintf */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS
  {0,IR(0, 0),IR(27372, 7)/* Export */,IR(0, 0),IR(96, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LINKAGE_TYPE
  {1,IR(0, 0),IR(27379, 7)/* Import */,IR(0, 0),IR(96, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LINKAGE_TYPE
  {2,IR(0, 0),IR(27386, 12)/* LinkOnceODR */,IR(0, 0),IR(96, 1),IR(222, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LINKAGE_TYPE
  {3,IR(0, 0),IR(27398, 8)/* WeakAMD */,IR(0, 0),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LINKAGE_TYPE
  {0,IR(0, 0),IR(27406, 14)/* UncachedINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {1,IR(0, 0),IR(27420, 12)/* CachedINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {2,IR(0, 0),IR(27432, 15)/* StreamingINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {3,IR(0, 0),IR(27447, 25)/* InvalidateAfterReadINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {4,IR(0, 0),IR(27472, 17)/* ConstCachedINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {1,IR(0, 0),IR(27489, 7)/* Unroll */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {2,IR(0, 0),IR(27496, 11)/* DontUnroll */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {4,IR(0, 0),IR(27507, 19)/* DependencyInfinite */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {8,IR(0, 1),IR(27526, 17)/* DependencyLength */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {16,IR(0, 1),IR(27543, 14)/* MinIterations */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {32,IR(0, 1),IR(27557, 14)/* MaxIterations */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {64,IR(0, 1),IR(27571, 18)/* IterationMultiple */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {128,IR(0, 1),IR(27589, 10)/* PeelCount */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {256,IR(0, 1),IR(27599, 13)/* PartialCount */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {65536,IR(0, 1),IR(21997, 25)/* InitiationIntervalALTERA */,IR(126, 1),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {131072,IR(0, 1),IR(22046, 21)/* MaxConcurrencyALTERA */,IR(127, 1),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {262144,IR(0, 1),IR(27612, 22)/* DependencyArrayALTERA */,IR(168, 1),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {524288,IR(0, 1),IR(22087, 21)/* PipelineEnableALTERA */,IR(128, 1),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {1048576,IR(0, 1),IR(27655, 19)/* LoopCoalesceALTERA */,IR(169, 1),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {2097152,IR(0, 1),IR(27692, 22)/* MaxInterleavingALTERA */,IR(170, 1),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {4194304,IR(0, 1),IR(27735, 27)/* SpeculatedIterationsALTERA */,IR(171, 1),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {8388608,IR(0, 0),IR(27788, 15)/* NoFusionALTERA */,IR(172, 1),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {16777216,IR(0, 1),IR(27817, 16)/* LoopCountALTERA */,IR(173, 1),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {33554432,IR(0, 1),IR(27848, 27)/* MaxReinvocationDelayALTERA */,IR(174, 1),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {268435456,IR(0, 1),IR(11929, 23)/* MultipleWaitQueuesQCOM */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {1,IR(0, 0),IR(27901, 29)/* MatrixASignedComponentsINTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {2,IR(0, 0),IR(27930, 29)/* MatrixBSignedComponentsINTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {4,IR(0, 0),IR(27959, 21)/* MatrixCBFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {8,IR(0, 0),IR(27980, 26)/* MatrixResultBFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {16,IR(0, 0),IR(28006, 23)/* MatrixAPackedInt8INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {32,IR(0, 0),IR(28029, 23)/* MatrixBPackedInt8INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {64,IR(0, 0),IR(28052, 23)/* MatrixAPackedInt4INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {128,IR(0, 0),IR(28075, 23)/* MatrixBPackedInt4INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {256,IR(0, 0),IR(28098, 17)/* MatrixATF32INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {512,IR(0, 0),IR(28115, 17)/* MatrixBTF32INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {1024,IR(0, 0),IR(28132, 26)/* MatrixAPackedFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {2048,IR(0, 0),IR(28158, 26)/* MatrixBPackedFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {4096,IR(0, 0),IR(28184, 27)/* MatrixAPackedBFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {8192,IR(0, 0),IR(28211, 27)/* MatrixBPackedBFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {16384,IR(0, 0),IR(28238, 29)/* MatrixAPackedFloat8E4M3INTEL */,IR(0, 0),IR(213, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {32768,IR(0, 0),IR(28267, 29)/* MatrixBPackedFloat8E4M3INTEL */,IR(0, 0),IR(213, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {65536,IR(0, 0),IR(28296, 29)/* MatrixAPackedFloat8E5M2INTEL */,IR(0, 0),IR(213, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {131072,IR(0, 0),IR(28325, 29)/* MatrixBPackedFloat8E5M2INTEL */,IR(0, 0),IR(213, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {262144,IR(0, 0),IR(28354, 29)/* MatrixAPackedFloat4E2M1INTEL */,IR(0, 0),IR(214, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {524288,IR(0, 0),IR(28383, 29)/* MatrixBPackedFloat4E2M1INTEL */,IR(0, 0),IR(214, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {1,IR(0, 0),IR(19435, 9)/* Volatile */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {2,IR(0, 1),IR(28412, 8)/* Aligned */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {4,IR(0, 0),IR(26721, 12)/* Nontemporal */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {8,IR(4, 1),IR(28420, 21)/* MakePointerAvailable */,IR(175, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {16,IR(4, 1),IR(28465, 19)/* MakePointerVisible */,IR(176, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {32,IR(0, 0),IR(28506, 18)/* NonPrivatePointer */,IR(177, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {65536,IR(10, 1),IR(28545, 20)/* AliasScopeINTELMask */,IR(0, 0),IR(151, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {131072,IR(10, 1),IR(28565, 17)/* NoAliasINTELMask */,IR(0, 0),IR(151, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {0,IR(0, 0),IR(28582, 7)/* Simple */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_MODEL
  {1,IR(0, 0),IR(28589, 8)/* GLSL450 */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_MODEL
  {2,IR(0, 0),IR(28597, 7)/* OpenCL */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_MODEL
  {3,IR(0, 0),IR(28604, 7)/* Vulkan */,IR(178, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_MODEL
  {0,IR(0, 0),IR(28621, 8)/* Relaxed */,IR(179, 1),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {2,IR(0, 0),IR(28629, 8)/* Acquire */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {4,IR(0, 0),IR(28637, 8)/* Release */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {8,IR(0, 0),IR(28645, 15)/* AcquireRelease */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {16,IR(0, 0),IR(28660, 23)/* SequentiallyConsistent */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {64,IR(0, 0),IR(28683, 14)/* UniformMemory */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {128,IR(0, 0),IR(28697, 15)/* SubgroupMemory */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {256,IR(0, 0),IR(28712, 16)/* WorkgroupMemory */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {512,IR(0, 0),IR(28728, 21)/* CrossWorkgroupMemory */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {1024,IR(0, 0),IR(28749, 20)/* AtomicCounterMemory */,IR(0, 0),IR(85, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {2048,IR(0, 0),IR(28769, 12)/* ImageMemory */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {4096,IR(0, 0),IR(28781, 13)/* OutputMemory */,IR(180, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {8192,IR(0, 0),IR(28810, 14)/* MakeAvailable */,IR(181, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {16384,IR(0, 0),IR(28841, 12)/* MakeVisible */,IR(182, 1),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {32768,IR(0, 0),IR(19435, 9)/* Volatile */,IR(0, 0),IR(210, 1),IR(91, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {0,IR(0, 0),IR(28868, 10)/* AutoINTEL */,IR(0, 0),IR(194, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS
  {0,IR(0, 0),IR(28878, 5)/* WRAP */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_OVERFLOW_MODES
  {1,IR(0, 0),IR(28883, 4)/* SAT */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_OVERFLOW_MODES
  {2,IR(0, 0),IR(28887, 9)/* SAT_ZERO */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_OVERFLOW_MODES
  {3,IR(0, 0),IR(28896, 8)/* SAT_SYM */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_OVERFLOW_MODES
  {0,IR(0, 0),IR(28904, 25)/* PackedVectorFormat4x8Bit */,IR(183, 1),IR(1, 0),IR(161, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_PACKED_VECTOR_FORMAT
  {0,IR(0, 0),IR(28957, 4)/* TRN */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {1,IR(0, 0),IR(28961, 9)/* TRN_ZERO */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {2,IR(0, 0),IR(28970, 4)/* RND */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {3,IR(0, 0),IR(28974, 9)/* RND_ZERO */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {4,IR(0, 0),IR(28983, 8)/* RND_INF */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {5,IR(0, 0),IR(28991, 12)/* RND_MIN_INF */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {6,IR(0, 0),IR(29003, 9)/* RND_CONV */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {7,IR(0, 0),IR(29012, 13)/* RND_CONV_ODD */,IR(0, 0),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {1,IR(0, 0),IR(29025, 25)/* RobustnessPerComponentNV */,IR(0, 0),IR(216, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {2,IR(0, 0),IR(29050, 23)/* RobustnessPerElementNV */,IR(0, 0),IR(216, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {0,IR(0, 0),IR(18881, 8)/* NoneKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {1,IR(0, 0),IR(29073, 10)/* OpaqueKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {2,IR(0, 0),IR(29083, 12)/* NoOpaqueKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {4,IR(0, 0),IR(29095, 23)/* TerminateOnFirstHitKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {8,IR(0, 0),IR(29118, 24)/* SkipClosestHitShaderKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {16,IR(0, 0),IR(29142, 27)/* CullBackFacingTrianglesKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {32,IR(0, 0),IR(29169, 28)/* CullFrontFacingTrianglesKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {64,IR(0, 0),IR(29197, 14)/* CullOpaqueKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {128,IR(0, 0),IR(29211, 16)/* CullNoOpaqueKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {256,IR(0, 0),IR(29227, 17)/* SkipTrianglesKHR */,IR(184, 1),IR(217, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {512,IR(0, 0),IR(29268, 13)/* SkipAABBsKHR */,IR(0, 0),IR(217, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {1024,IR(0, 0),IR(29281, 30)/* ForceOpacityMicromap2StateKHR */,IR(185, 1),IR(218, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {0,IR(0, 0),IR(29341, 41)/* RayQueryCandidateIntersectionTriangleKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE
  {1,IR(0, 0),IR(29382, 37)/* RayQueryCandidateIntersectionAABBKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE
  {0,IR(0, 0),IR(29419, 37)/* RayQueryCommittedIntersectionNoneKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {1,IR(0, 0),IR(29456, 41)/* RayQueryCommittedIntersectionTriangleKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {2,IR(0, 0),IR(29497, 42)/* RayQueryCommittedIntersectionGeneratedKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {0,IR(0, 0),IR(29539, 33)/* RayQueryCandidateIntersectionKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION
  {1,IR(0, 0),IR(29572, 33)/* RayQueryCommittedIntersectionKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {1,IR(0, 0),IR(29605, 12)/* ClampToEdge */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {2,IR(0, 0),IR(29617, 6)/* Clamp */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {3,IR(0, 0),IR(29623, 7)/* Repeat */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {4,IR(0, 0),IR(29630, 15)/* RepeatMirrored */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {0,IR(0, 0),IR(29645, 8)/* Nearest */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE
  {1,IR(0, 0),IR(29653, 7)/* Linear */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE
  {0,IR(0, 0),IR(29660, 8)/* Unknown */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {1,IR(0, 0),IR(29668, 8)/* Rgba32f */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {2,IR(0, 0),IR(29676, 8)/* Rgba16f */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {3,IR(0, 0),IR(29684, 5)/* R32f */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4,IR(0, 0),IR(29689, 6)/* Rgba8 */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {5,IR(0, 0),IR(29695, 11)/* Rgba8Snorm */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {6,IR(0, 0),IR(29706, 6)/* Rg32f */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {7,IR(0, 0),IR(29712, 6)/* Rg16f */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {8,IR(0, 0),IR(29718, 13)/* R11fG11fB10f */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {9,IR(0, 0),IR(29731, 5)/* R16f */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {10,IR(0, 0),IR(29736, 7)/* Rgba16 */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {11,IR(0, 0),IR(29743, 8)/* Rgb10A2 */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {12,IR(0, 0),IR(29751, 5)/* Rg16 */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {13,IR(0, 0),IR(29756, 4)/* Rg8 */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {14,IR(0, 0),IR(29760, 4)/* R16 */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {15,IR(0, 0),IR(29764, 3)/* R8 */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {16,IR(0, 0),IR(29767, 12)/* Rgba16Snorm */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {17,IR(0, 0),IR(29779, 10)/* Rg16Snorm */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {18,IR(0, 0),IR(29789, 9)/* Rg8Snorm */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {19,IR(0, 0),IR(29798, 9)/* R16Snorm */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {20,IR(0, 0),IR(29807, 8)/* R8Snorm */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {21,IR(0, 0),IR(29815, 8)/* Rgba32i */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {22,IR(0, 0),IR(29823, 8)/* Rgba16i */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {23,IR(0, 0),IR(29831, 7)/* Rgba8i */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {24,IR(0, 0),IR(29838, 5)/* R32i */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {25,IR(0, 0),IR(29843, 6)/* Rg32i */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {26,IR(0, 0),IR(29849, 6)/* Rg16i */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {27,IR(0, 0),IR(29855, 5)/* Rg8i */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {28,IR(0, 0),IR(29860, 5)/* R16i */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {29,IR(0, 0),IR(29865, 4)/* R8i */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {30,IR(0, 0),IR(29869, 9)/* Rgba32ui */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {31,IR(0, 0),IR(29878, 9)/* Rgba16ui */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {32,IR(0, 0),IR(29887, 8)/* Rgba8ui */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {33,IR(0, 0),IR(29895, 6)/* R32ui */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {34,IR(0, 0),IR(29901, 10)/* Rgb10a2ui */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {35,IR(0, 0),IR(29911, 7)/* Rg32ui */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {36,IR(0, 0),IR(29918, 7)/* Rg16ui */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {37,IR(0, 0),IR(29925, 6)/* Rg8ui */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {38,IR(0, 0),IR(29931, 6)/* R16ui */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {39,IR(0, 0),IR(29937, 5)/* R8ui */,IR(0, 0),IR(219, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {40,IR(0, 0),IR(29942, 6)/* R64ui */,IR(0, 0),IR(220, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {41,IR(0, 0),IR(29948, 5)/* R64i */,IR(0, 0),IR(220, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4510,IR(0, 0),IR(29953, 9)/* NV12QCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4511,IR(0, 0),IR(29962, 10)/* NV12YQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4512,IR(0, 0),IR(29972, 11)/* NV12UVQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4513,IR(0, 0),IR(29983, 9)/* P010QCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4514,IR(0, 0),IR(29992, 10)/* P010YQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4515,IR(0, 0),IR(30002, 11)/* P010UVQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4516,IR(0, 0),IR(30013, 9)/* TP10QCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4517,IR(0, 0),IR(30022, 10)/* TP10YQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4518,IR(0, 0),IR(30032, 11)/* TP10UVQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4519,IR(0, 0),IR(30043, 17)/* UNORM_MIPI10QCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4520,IR(0, 0),IR(30060, 17)/* UNORM_MIPI12QCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4521,IR(0, 0),IR(30077, 20)/* UNSIGNED_MIPI10QCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4522,IR(0, 0),IR(30097, 20)/* UNSIGNED_MIPI12QCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4523,IR(0, 0),IR(30117, 19)/* CompressedRGBAQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4524,IR(0, 0),IR(30136, 19)/* CompressedRGBxQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4525,IR(0, 0),IR(30155, 19)/* CompressedNV12QCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4526,IR(0, 0),IR(30174, 20)/* CompressedNV12YQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4527,IR(0, 0),IR(30194, 21)/* CompressedNV12UVQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4528,IR(0, 0),IR(30215, 19)/* CompressedP010QCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4529,IR(0, 0),IR(30234, 20)/* CompressedP010YQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4530,IR(0, 0),IR(30254, 21)/* CompressedP010UVQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4531,IR(0, 0),IR(30275, 19)/* CompressedTP10QCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4532,IR(0, 0),IR(30294, 20)/* CompressedTP10YQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4533,IR(0, 0),IR(30314, 21)/* CompressedTP10UVQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4534,IR(0, 0),IR(30335, 21)/* CompressedNV124RQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4535,IR(0, 0),IR(30356, 22)/* CompressedNV124RYQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4536,IR(0, 0),IR(30378, 23)/* CompressedNV124RUVQCOM */,IR(0, 0),IR(221, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {0,IR(0, 0),IR(30401, 12)/* CrossDevice */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {1,IR(0, 0),IR(30413, 7)/* Device */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {2,IR(0, 0),IR(30420, 10)/* Workgroup */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {3,IR(0, 0),IR(30430, 9)/* Subgroup */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {4,IR(0, 0),IR(30439, 11)/* Invocation */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {5,IR(0, 0),IR(30450, 12)/* QueueFamily */,IR(186, 1),IR(210, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {6,IR(0, 0),IR(30477, 14)/* ShaderCallKHR */,IR(0, 0),IR(62, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SELECTION_CONTROL
  {1,IR(0, 0),IR(30491, 8)/* Flatten */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SELECTION_CONTROL
  {2,IR(0, 0),IR(30499, 12)/* DontFlatten */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SELECTION_CONTROL
  {1,IR(0, 0),IR(30511, 29)/* IdentifierPossibleDuplicates */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_BUILD_IDENTIFIER_FLAGS
  {0,IR(0, 0),IR(17771, 12)/* Unspecified */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {1,IR(0, 0),IR(17783, 8)/* Address */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {2,IR(0, 0),IR(17791, 8)/* Boolean */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {3,IR(0, 0),IR(17799, 6)/* Float */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {4,IR(0, 0),IR(17805, 7)/* Signed */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {5,IR(0, 0),IR(17812, 11)/* SignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {6,IR(0, 0),IR(17823, 9)/* Unsigned */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {7,IR(0, 0),IR(17832, 13)/* UnsignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {0,IR(0, 0),IR(17845, 6)/* Class */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {1,IR(0, 0),IR(17851, 10)/* Structure */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {2,IR(0, 0),IR(17861, 6)/* Union */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {0,IR(0, 0),IR(17867, 15)/* ImportedModule */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY
  {1,IR(0, 0),IR(17882, 20)/* ImportedDeclaration */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {1,IR(0, 0),IR(17907, 16)/* FlagIsProtected */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {2,IR(0, 0),IR(17923, 14)/* FlagIsPrivate */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {3,IR(0, 0),IR(17937, 13)/* FlagIsPublic */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {4,IR(0, 0),IR(17950, 12)/* FlagIsLocal */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {8,IR(0, 0),IR(17962, 17)/* FlagIsDefinition */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {16,IR(0, 0),IR(17979, 12)/* FlagFwdDecl */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {32,IR(0, 0),IR(17991, 15)/* FlagArtificial */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {64,IR(0, 0),IR(18006, 13)/* FlagExplicit */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {128,IR(0, 0),IR(18019, 15)/* FlagPrototyped */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {256,IR(0, 0),IR(18034, 18)/* FlagObjectPointer */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {512,IR(0, 0),IR(18052, 17)/* FlagStaticMember */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {1024,IR(0, 0),IR(18069, 21)/* FlagIndirectVariable */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {2048,IR(0, 0),IR(18090, 20)/* FlagLValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {4096,IR(0, 0),IR(18110, 20)/* FlagRValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {8192,IR(0, 0),IR(18130, 16)/* FlagIsOptimized */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {16384,IR(0, 0),IR(18146, 16)/* FlagIsEnumClass */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {32768,IR(0, 0),IR(18162, 20)/* FlagTypePassByValue */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {65536,IR(0, 0),IR(18182, 24)/* FlagTypePassByReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {131072,IR(0, 0),IR(30540, 26)/* FlagUnknownPhysicalLayout */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {0,IR(0, 0),IR(18206, 6)/* Deref */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {1,IR(0, 0),IR(18212, 5)/* Plus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {2,IR(0, 0),IR(18217, 6)/* Minus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {3,IR(10, 1),IR(18256, 11)/* PlusUconst */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {4,IR(36, 2),IR(18267, 9)/* BitPiece */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {5,IR(0, 0),IR(18276, 5)/* Swap */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {6,IR(0, 0),IR(18281, 7)/* Xderef */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {7,IR(0, 0),IR(18288, 11)/* StackValue */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {8,IR(10, 1),IR(18299, 7)/* Constu */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {9,IR(36, 2),IR(18306, 9)/* Fragment */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {0,IR(0, 0),IR(18315, 10)/* ConstType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {1,IR(0, 0),IR(18325, 13)/* VolatileType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {2,IR(0, 0),IR(18338, 13)/* RestrictType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {3,IR(0, 0),IR(18351, 11)/* AtomicType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {0,IR(0, 0),IR(29660, 8)/* Unknown */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {1,IR(0, 0),IR(30566, 5)/* ESSL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {2,IR(0, 0),IR(30571, 5)/* GLSL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {3,IR(0, 0),IR(30576, 9)/* OpenCL_C */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {4,IR(0, 0),IR(30585, 11)/* OpenCL_CPP */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {5,IR(0, 0),IR(30596, 5)/* HLSL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {6,IR(0, 0),IR(30601, 15)/* CPP_for_OpenCL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {7,IR(0, 0),IR(30616, 5)/* SYCL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {8,IR(0, 0),IR(30621, 7)/* HERO_C */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {9,IR(0, 0),IR(30628, 5)/* NZSL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {10,IR(0, 0),IR(30633, 5)/* WGSL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {11,IR(0, 0),IR(30638, 6)/* Slang */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {12,IR(0, 0),IR(30644, 4)/* Zig */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {13,IR(0, 0),IR(30648, 5)/* Rust */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {14,IR(0, 0),IR(30653, 5)/* Pred */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {15,IR(0, 0),IR(30658, 9)/* ApilaJai */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {0,IR(0, 0),IR(30667, 16)/* UniformConstant */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {1,IR(0, 0),IR(30683, 6)/* Input */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {2,IR(0, 0),IR(19486, 8)/* Uniform */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {3,IR(0, 0),IR(30689, 7)/* Output */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {4,IR(0, 0),IR(30420, 10)/* Workgroup */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5,IR(0, 0),IR(30696, 15)/* CrossWorkgroup */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {6,IR(0, 0),IR(30711, 8)/* Private */,IR(0, 0),IR(222, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {7,IR(0, 0),IR(30719, 9)/* Function */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {8,IR(0, 0),IR(30728, 8)/* Generic */,IR(0, 0),IR(224, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {9,IR(0, 0),IR(30736, 13)/* PushConstant */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {10,IR(0, 0),IR(30749, 14)/* AtomicCounter */,IR(0, 0),IR(85, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {11,IR(0, 0),IR(30763, 6)/* Image */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {12,IR(0, 0),IR(30769, 14)/* StorageBuffer */,IR(0, 0),IR(3, 1),IR(223, 2),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {4172,IR(0, 0),IR(30783, 13)/* TileImageEXT */,IR(0, 0),IR(163, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {4491,IR(0, 0),IR(30796, 19)/* TileAttachmentQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5068,IR(0, 0),IR(30815, 16)/* NodePayloadAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5328,IR(0, 0),IR(30831, 16)/* CallableDataKHR */,IR(187, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5329,IR(0, 0),IR(30862, 24)/* IncomingCallableDataKHR */,IR(188, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5338,IR(0, 0),IR(30909, 14)/* RayPayloadKHR */,IR(189, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5339,IR(0, 0),IR(30936, 16)/* HitAttributeKHR */,IR(190, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5342,IR(0, 0),IR(30967, 22)/* IncomingRayPayloadKHR */,IR(191, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5343,IR(0, 0),IR(31010, 22)/* ShaderRecordBufferKHR */,IR(192, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5349,IR(0, 0),IR(31053, 22)/* PhysicalStorageBuffer */,IR(193, 1),IR(2, 1),IR(0, 2),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5385,IR(0, 0),IR(31100, 21)/* HitObjectAttributeNV */,IR(0, 0),IR(139, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5402,IR(0, 0),IR(31121, 24)/* TaskPayloadWorkgroupEXT */,IR(0, 0),IR(55, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5411,IR(0, 0),IR(31145, 22)/* HitObjectAttributeEXT */,IR(0, 0),IR(140, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5605,IR(0, 0),IR(31167, 17)/* CodeSectionINTEL */,IR(0, 0),IR(225, 1),IR(118, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5936,IR(0, 0),IR(31184, 17)/* DeviceOnlyALTERA */,IR(194, 1),IR(226, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5937,IR(0, 0),IR(31217, 15)/* HostOnlyALTERA */,IR(195, 1),IR(226, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {0,IR(0, 0),IR(27406, 14)/* UncachedINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {1,IR(0, 0),IR(31246, 18)/* WriteThroughINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {2,IR(0, 0),IR(31264, 15)/* WriteBackINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {3,IR(0, 0),IR(27432, 15)/* StreamingINTEL */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {0,IR(0, 0),IR(17902, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {1,IR(10, 1),IR(31279, 11)/* TensorView */,IR(0, 0),IR(227, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {2,IR(10, 1),IR(31290, 11)/* DecodeFunc */,IR(0, 0),IR(110, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {4,IR(10, 1),IR(31301, 17)/* DecodeVectorFunc */,IR(0, 0),IR(228, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {0,IR(0, 0),IR(31318, 10)/* Undefined */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {1,IR(0, 0),IR(19444, 9)/* Constant */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {2,IR(0, 0),IR(29605, 12)/* ClampToEdge */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {3,IR(0, 0),IR(29623, 7)/* Repeat */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {4,IR(0, 0),IR(29630, 15)/* RepeatMirrored */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {0,IR(0, 0),IR(31328, 8)/* NoneARM */,IR(0, 0),IR(229, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {1,IR(0, 0),IR(31336, 15)/* NontemporalARM */,IR(0, 0),IR(229, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {2,IR(10, 1),IR(31351, 20)/* OutOfBoundsValueARM */,IR(0, 0),IR(229, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {4,IR(10, 1),IR(31371, 24)/* MakeElementAvailableARM */,IR(0, 0),IR(229, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {8,IR(10, 1),IR(31395, 22)/* MakeElementVisibleARM */,IR(0, 0),IR(229, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {16,IR(0, 0),IR(31417, 21)/* NonPrivateElementARM */,IR(0, 0),IR(229, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
}};

// Maps an operand kind to possible operands for that kind.
// The result is an IndexRange into kOperandsByValue, and the operands
// are sorted by value within that span.
// An optional variant of a kind maps to the details for the corresponding
// concrete operand kind.
IndexRange OperandByValueRangeForKind(spv_operand_type_t type) {
  switch(type) {
    case SPV_OPERAND_TYPE_ACCESS_QUALIFIER: return IR(0, 3);
    case SPV_OPERAND_TYPE_ACCESS_SHAPE: return IR(3, 4);
    case SPV_OPERAND_TYPE_ADDRESSING_MODEL: return IR(7, 4);
    case SPV_OPERAND_TYPE_BUILT_IN: return IR(11, 130);
    case SPV_OPERAND_TYPE_CAPABILITY: return IR(141, 323);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(464, 8);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE: return IR(472, 3);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY: return IR(475, 2);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS: return IR(477, 19);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION: return IR(496, 10);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER: return IR(506, 4);
    case SPV_OPERAND_TYPE_COMPONENT_TYPE: return IR(510, 15);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT: return IR(525, 4);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS: return IR(529, 6);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE: return IR(535, 3);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE: return IR(538, 3);
    case SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT: return IR(541, 4);
    case SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(545, 8);
    case SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE: return IR(553, 3);
    case SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS: return IR(556, 16);
    case SPV_OPERAND_TYPE_DEBUG_OPERATION: return IR(572, 9);
    case SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER: return IR(581, 3);
    case SPV_OPERAND_TYPE_DECORATION: return IR(584, 152);
    case SPV_OPERAND_TYPE_DIMENSIONALITY: return IR(736, 8);
    case SPV_OPERAND_TYPE_EXECUTION_MODE: return IR(744, 101);
    case SPV_OPERAND_TYPE_EXECUTION_MODEL: return IR(845, 17);
    case SPV_OPERAND_TYPE_FPDENORM_MODE: return IR(862, 2);
    case SPV_OPERAND_TYPE_FPENCODING: return IR(864, 8);
    case SPV_OPERAND_TYPE_FPOPERATION_MODE: return IR(872, 2);
    case SPV_OPERAND_TYPE_FP_FAST_MATH_MODE: return IR(874, 9);
    case SPV_OPERAND_TYPE_FP_ROUNDING_MODE: return IR(883, 4);
    case SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE: return IR(887, 4);
    case SPV_OPERAND_TYPE_FUNCTION_CONTROL: return IR(891, 6);
    case SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE: return IR(897, 9);
    case SPV_OPERAND_TYPE_GATHER_MODES: return IR(906, 4);
    case SPV_OPERAND_TYPE_GROUP_OPERATION: return IR(910, 7);
    case SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER: return IR(917, 4);
    case SPV_OPERAND_TYPE_IMAGE: return IR(921, 17);
    case SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE: return IR(938, 26);
    case SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER: return IR(964, 20);
    case SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER: return IR(984, 2);
    case SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS: return IR(986, 3);
    case SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO: return IR(989, 2);
    case SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS: return IR(991, 2);
    case SPV_OPERAND_TYPE_LINKAGE_TYPE: return IR(993, 4);
    case SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL: return IR(997, 5);
    case SPV_OPERAND_TYPE_LOOP_CONTROL: return IR(1002, 21);
    case SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS: return IR(1023, 21);
    case SPV_OPERAND_TYPE_MEMORY_ACCESS: return IR(1044, 9);
    case SPV_OPERAND_TYPE_MEMORY_MODEL: return IR(1053, 4);
    case SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID: return IR(1057, 15);
    case SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS: return IR(1072, 1);
    case SPV_OPERAND_TYPE_OVERFLOW_MODES: return IR(1073, 4);
    case SPV_OPERAND_TYPE_PACKED_VECTOR_FORMAT: return IR(1077, 1);
    case SPV_OPERAND_TYPE_QUANTIZATION_MODES: return IR(1078, 8);
    case SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS: return IR(1086, 3);
    case SPV_OPERAND_TYPE_RAY_FLAGS: return IR(1089, 12);
    case SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE: return IR(1101, 2);
    case SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE: return IR(1103, 3);
    case SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION: return IR(1106, 2);
    case SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE: return IR(1108, 5);
    case SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE: return IR(1113, 2);
    case SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT: return IR(1115, 69);
    case SPV_OPERAND_TYPE_SCOPE_ID: return IR(1184, 7);
    case SPV_OPERAND_TYPE_SELECTION_CONTROL: return IR(1191, 3);
    case SPV_OPERAND_TYPE_SHDEBUG100_BUILD_IDENTIFIER_FLAGS: return IR(1194, 1);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(1195, 8);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE: return IR(1203, 3);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY: return IR(1206, 2);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS: return IR(1208, 20);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION: return IR(1228, 10);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER: return IR(1238, 4);
    case SPV_OPERAND_TYPE_SOURCE_LANGUAGE: return IR(1242, 16);
    case SPV_OPERAND_TYPE_STORAGE_CLASS: return IR(1258, 29);
    case SPV_OPERAND_TYPE_STORE_CACHE_CONTROL: return IR(1287, 4);
    case SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS: return IR(1291, 4);
    case SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE: return IR(1295, 5);
    case SPV_OPERAND_TYPE_TENSOR_OPERANDS: return IR(1300, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_IMAGE: return IR(921, 17);
    case SPV_OPERAND_TYPE_OPTIONAL_ACCESS_QUALIFIER: return IR(0, 3);
    case SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS: return IR(1044, 9);
    case SPV_OPERAND_TYPE_OPTIONAL_PACKED_VECTOR_FORMAT: return IR(1077, 1);
    case SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS: return IR(529, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS: return IR(1023, 21);
    case SPV_OPERAND_TYPE_OPTIONAL_RAW_ACCESS_CHAIN_OPERANDS: return IR(1086, 3);
    case SPV_OPERAND_TYPE_OPTIONAL_FPENCODING: return IR(864, 8);
    case SPV_OPERAND_TYPE_OPTIONAL_TENSOR_OPERANDS: return IR(1300, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_CAPABILITY: return IR(141, 323);
    default: break;
  }
  return IR(0,0);
}

// Operand names and index into kOperandsByValue, ordered by (operand kind, name)
// The fields in order are:
//   name, either the primary name or an alias, indexing into kStrings
//   index into the kOperandsByValue array
static const std::array<NameIndex, 1506> kOperandNames{{
  {IR(6269, 9), 0}, // 0 ReadOnly in SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {IR(6295, 10), 2}, // 1 ReadWrite in SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {IR(6285, 10), 1}, // 2 WriteOnly in SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {IR(6305, 19), 3}, // 3 AccessShape2x1QCOM in SPV_OPERAND_TYPE_ACCESS_SHAPE
  {IR(6362, 19), 6}, // 4 AccessShape2x2QCOM in SPV_OPERAND_TYPE_ACCESS_SHAPE
  {IR(6324, 19), 4}, // 5 AccessShape3x1QCOM in SPV_OPERAND_TYPE_ACCESS_SHAPE
  {IR(6343, 19), 5}, // 6 AccessShape4x1QCOM in SPV_OPERAND_TYPE_ACCESS_SHAPE
  {IR(6381, 8), 7}, // 7 Logical in SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {IR(6389, 11), 8}, // 8 Physical32 in SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {IR(6410, 11), 9}, // 9 Physical64 in SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {IR(6421, 24), 10}, // 10 PhysicalStorageBuffer64 in SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {IR(6445, 27), 10}, // 11 PhysicalStorageBuffer64EXT in SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {IR(8471, 13), 99}, // 12 BaryCoordKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8484, 12), 99}, // 13 BaryCoordNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7750, 20), 72}, // 14 BaryCoordNoPerspAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7770, 28), 73}, // 15 BaryCoordNoPerspCentroidAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8519, 20), 100}, // 16 BaryCoordNoPerspKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8539, 19), 100}, // 17 BaryCoordNoPerspNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7798, 26), 74}, // 18 BaryCoordNoPerspSampleAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7895, 22), 78}, // 19 BaryCoordPullModelAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7824, 19), 75}, // 20 BaryCoordSmoothAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7843, 27), 76}, // 21 BaryCoordSmoothCentroidAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7870, 25), 77}, // 22 BaryCoordSmoothSampleAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7554, 13), 63}, // 23 BaseInstance in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7528, 11), 62}, // 24 BaseVertex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6529, 13), 13}, // 25 ClipDistance in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8378, 22), 94}, // 26 ClipDistancePerViewNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9677, 12), 138}, // 27 ClusterIDNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7292, 13), 53}, // 28 CoreCountARM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7266, 10), 52}, // 29 CoreIDARM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7305, 13), 54}, // 30 CoreMaxIDARM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6542, 13), 14}, // 31 CullDistance in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8400, 22), 95}, // 32 CullDistancePerViewNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9730, 12), 139}, // 33 CullMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8726, 17), 106}, // 34 CullPrimitiveEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9130, 17), 120}, // 35 CurrentRayTimeNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9757, 33), 140}, // 36 DeviceBarrierExecutionValidINTEL in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9790, 24), 140}, // 37 DeviceBarrierValidINTEL in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7624, 12), 66}, // 38 DeviceIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7567, 10), 64}, // 39 DrawIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7056, 22), 41}, // 40 EnqueuedWorkgroupSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6826, 10), 25}, // 41 FragCoord in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6912, 10), 31}, // 42 FragDepth in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8604, 23), 102}, // 43 FragInvocationCountEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8558, 12), 101}, // 44 FragSizeEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7917, 18), 79}, // 45 FragStencilRefEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8570, 15), 101}, // 46 FragmentSizeNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6847, 12), 27}, // 47 FrontFacing in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8290, 16), 90}, // 48 FullyCoveredEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6997, 19), 37}, // 49 GlobalInvocationId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7091, 15), 43}, // 50 GlobalLinearId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7078, 13), 42}, // 51 GlobalOffset in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7045, 11), 40}, // 52 GlobalSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6922, 17), 32}, // 53 HelperInvocation in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8064, 21), 84}, // 54 HitInstanceLevelAMDX in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9432, 11), 127}, // 55 HitIsLSSNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9390, 14), 126}, // 56 HitIsSphereNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9612, 33), 135}, // 57 HitKindBackFacingMicroTriangleNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9578, 34), 134}, // 58 HitKindFrontFacingMicroTriangleNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9109, 11), 119}, // 59 HitKindKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9120, 10), 119}, // 60 HitKindNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9560, 18), 133}, // 61 HitLSSPositionsNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9663, 14), 137}, // 62 HitLSSRadiiNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9294, 37), 123}, // 63 HitMicroTriangleVertexBarycentricsNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9227, 34), 122}, // 64 HitMicroTriangleVertexPositionsNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9482, 20), 128}, // 65 HitSpherePositionNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9645, 18), 136}, // 66 HitSphereRadiusNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9102, 7), 118}, // 67 HitTNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9170, 30), 121}, // 68 HitTriangleVertexPositionsKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9331, 20), 124}, // 69 IncomingRayFlagsKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9351, 19), 124}, // 70 IncomingRayFlagsNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8991, 23), 115}, // 71 InstanceCustomIndexKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9014, 22), 115}, // 72 InstanceCustomIndexNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6564, 11), 16}, // 73 InstanceId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7252, 14), 51}, // 74 InstanceIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6665, 13), 18}, // 75 InvocationId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8627, 22), 102}, // 76 InvocationsPerPixelNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8743, 12), 107}, // 77 LaunchIdKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8755, 11), 107}, // 78 LaunchIdNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8766, 14), 108}, // 79 LaunchSizeKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8780, 13), 108}, // 80 LaunchSizeNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6678, 6), 19}, // 81 Layer in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8422, 15), 96}, // 82 LayerPerViewNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6979, 18), 36}, // 83 LocalInvocationId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7016, 21), 38}, // 84 LocalInvocationIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8437, 16), 97}, // 85 MeshViewCountNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8453, 18), 98}, // 86 MeshViewIndicesNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7182, 21), 47}, // 87 NumEnqueuedSubgroups in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7169, 13), 46}, // 88 NumSubgroups in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6939, 14), 33}, // 89 NumWorkgroups in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8906, 22), 112}, // 90 ObjectRayDirectionKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8928, 21), 112}, // 91 ObjectRayDirectionNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8869, 19), 111}, // 92 ObjectRayOriginKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8888, 18), 111}, // 93 ObjectRayOriginNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9036, 17), 116}, // 94 ObjectToWorldKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9053, 16), 116}, // 95 ObjectToWorldNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6812, 14), 24}, // 96 PatchVertices in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6836, 11), 26}, // 97 PointCoord in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6519, 10), 12}, // 98 PointSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6503, 9), 11}, // 99 Position in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8230, 18), 88}, // 100 PositionPerViewNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8342, 17), 92}, // 101 PrimitiveCountNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6575, 12), 17}, // 102 PrimitiveId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8359, 19), 93}, // 103 PrimitiveIndicesNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8674, 24), 104}, // 104 PrimitiveLineIndicesEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8649, 25), 103}, // 105 PrimitivePointIndicesEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7577, 24), 65}, // 106 PrimitiveShadingRateKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8698, 28), 105}, // 107 PrimitiveTriangleIndicesEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9370, 20), 125}, // 108 RayGeometryIndexKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8970, 11), 114}, // 109 RayTmaxKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8981, 10), 114}, // 110 RayTmaxNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8949, 11), 113}, // 111 RayTminKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8960, 10), 113}, // 112 RayTminNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7952, 29), 80}, // 113 RemainingRecursionLevelsAMDX in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8048, 16), 83}, // 114 ResourceHeapEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9534, 10), 130}, // 115 SMCountNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9553, 7), 132}, // 116 SMIDNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6859, 9), 28}, // 117 SampleId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6901, 11), 30}, // 118 SampleMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6886, 15), 29}, // 119 SamplePosition in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8015, 15), 82}, // 120 SamplerHeapEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8167, 20), 86}, // 121 SecondaryPositionNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8206, 24), 87}, // 122 SecondaryViewportMaskNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7999, 16), 81}, // 123 ShaderIndexAMDX in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7668, 15), 68}, // 124 ShadingRateKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7341, 15), 57}, // 125 SubgroupEqMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7356, 18), 57}, // 126 SubgroupEqMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7396, 15), 58}, // 127 SubgroupGeMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7411, 18), 58}, // 128 SubgroupGeMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7429, 15), 59}, // 129 SubgroupGtMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7444, 18), 59}, // 130 SubgroupGtMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7203, 11), 48}, // 131 SubgroupId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7462, 15), 60}, // 132 SubgroupLeMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7477, 18), 60}, // 133 SubgroupLeMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7214, 26), 49}, // 134 SubgroupLocalInvocationId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7495, 15), 61}, // 135 SubgroupLtMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7510, 18), 61}, // 136 SubgroupLtMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7153, 16), 45}, // 137 SubgroupMaxSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7106, 13), 44}, // 138 SubgroupSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8330, 12), 91}, // 139 TaskCountNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6802, 10), 23}, // 140 TessCoord in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6787, 15), 22}, // 141 TessLevelInner in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6772, 15), 21}, // 142 TessLevelOuter in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7732, 18), 71}, // 143 TileApronSizeQCOM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7714, 18), 70}, // 144 TileDimensionQCOM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7683, 15), 69}, // 145 TileOffsetQCOM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6555, 9), 15}, // 146 VertexId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7240, 12), 50}, // 147 VertexIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7648, 10), 67}, // 148 ViewIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6724, 14), 20}, // 149 ViewportIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8131, 15), 85}, // 150 ViewportMaskNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8268, 22), 89}, // 151 ViewportMaskPerViewNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7318, 10), 55}, // 152 WarpIDARM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9544, 9), 131}, // 153 WarpIDNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7328, 13), 56}, // 154 WarpMaxIDARM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9502, 13), 129}, // 155 WarpsPerSMNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7037, 8), 39}, // 156 WorkDim in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6967, 12), 35}, // 157 WorkgroupId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6953, 14), 34}, // 158 WorkgroupSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8828, 21), 110}, // 159 WorldRayDirectionKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8849, 20), 110}, // 160 WorldRayDirectionNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8793, 18), 109}, // 161 WorldRayOriginKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8811, 17), 109}, // 162 WorldRayOriginNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9069, 17), 117}, // 163 WorldToObjectKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9086, 16), 117}, // 164 WorldToObjectNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(12230, 9), 283}, // 165 AbortKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6400, 10), 145}, // 166 Addresses in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15768, 35), 394}, // 167 ArbitraryPrecisionFixedPointALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15803, 34), 394}, // 168 ArbitraryPrecisionFixedPointINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15240, 38), 382}, // 169 ArbitraryPrecisionFloatingPointALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15278, 37), 382}, // 170 ArbitraryPrecisionFloatingPointINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15175, 33), 381}, // 171 ArbitraryPrecisionIntegersALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15208, 32), 381}, // 172 ArbitraryPrecisionIntegersINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16520, 19), 420}, // 173 ArithmeticFenceEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14813, 9), 367}, // 174 AsmINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17312, 23), 445}, // 175 AtomicBFloat16AddINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17429, 29), 450}, // 176 AtomicBFloat16LoadStoreINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17335, 26), 446}, // 177 AtomicBFloat16MinMaxINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16421, 20), 416}, // 178 AtomicFloat16AddEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14868, 23), 370}, // 179 AtomicFloat16MinMaxEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14064, 22), 337}, // 180 AtomicFloat16VectorNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16337, 20), 412}, // 181 AtomicFloat32AddEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14822, 23), 368}, // 182 AtomicFloat32MinMaxEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16357, 20), 413}, // 183 AtomicFloat64AddEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14845, 23), 369}, // 184 AtomicFloat64MinMaxEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17379, 32), 448}, // 185 AtomicInt16CompareExchangeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9986, 14), 161}, // 186 AtomicStorage in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11443, 17), 242}, // 187 AtomicStorageOps in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17066, 22), 436}, // 188 BFloat16ArithmeticEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16462, 24), 418}, // 189 BFloat16ConversionINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12201, 29), 282}, // 190 BFloat16CooperativeMatrixKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12179, 22), 281}, // 191 BFloat16DotProductKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11867, 19), 263}, // 192 BFloat16MulAddQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12163, 16), 280}, // 193 BFloat16TypeKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17609, 20), 458}, // 194 BindlessImagesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14001, 18), 334}, // 195 BindlessTextureNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16232, 16), 407}, // 196 BitInstructions in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11094, 18), 226}, // 197 BitcastExtractEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15970, 20), 398}, // 198 BlockingPipesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15990, 19), 398}, // 199 BlockingPipesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17570, 19), 456}, // 200 CacheControlsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6529, 13), 171}, // 201 ClipDistance in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13603, 32), 322}, // 202 ComputeDerivativeGroupLinearKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13635, 31), 322}, // 203 ComputeDerivativeGroupLinearNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12453, 31), 301}, // 204 ComputeDerivativeGroupQuadsKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12484, 30), 301}, // 205 ComputeDerivativeGroupQuadsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12239, 16), 285}, // 206 ConstantDataKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14402, 30), 350}, // 207 CooperativeMatrixBlockLoadsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11812, 32), 261}, // 208 CooperativeMatrixConversionQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14161, 32), 345}, // 209 CooperativeMatrixConversionsEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14254, 31), 347}, // 210 CooperativeMatrixConversionsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14513, 32), 355}, // 211 CooperativeMatrixDecodeVectorNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14460, 34), 353}, // 212 CooperativeMatrixGetCoordinateEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11021, 21), 405}, // 213 CooperativeMatrixKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10956, 28), 219}, // 214 CooperativeMatrixLayoutsARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13691, 20), 324}, // 215 CooperativeMatrixNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14285, 41), 348}, // 216 CooperativeMatrixPerElementOperationsEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14326, 40), 348}, // 217 CooperativeMatrixPerElementOperationsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14193, 31), 346}, // 218 CooperativeMatrixReductionsEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14224, 30), 346}, // 219 CooperativeMatrixReductionsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14366, 36), 349}, // 220 CooperativeMatrixTensorAddressingNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14545, 21), 356}, // 221 CooperativeVectorEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14044, 20), 336}, // 222 CooperativeVectorNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14566, 29), 357}, // 223 CooperativeVectorTrainingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14432, 28), 351}, // 224 CooperativeVectorTrainingNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7276, 16), 211}, // 225 CoreBuiltinsARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6542, 13), 172}, // 226 CullDistance in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16441, 21), 417}, // 227 DebugInfoModuleINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13814, 25), 329}, // 228 DemoteToHelperInvocation in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13839, 28), 329}, // 229 DemoteToHelperInvocationEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11582, 18), 248}, // 230 DenormFlushToZero in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11567, 15), 247}, // 231 DenormPreserve in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10433, 18), 190}, // 232 DerivativeControl in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8030, 18), 284}, // 233 DescriptorHeapEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9814, 19), 427}, // 234 DeviceBarrierINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9957, 14), 159}, // 235 DeviceEnqueue in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7636, 12), 238}, // 236 DeviceGroup in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13867, 23), 330}, // 237 DisplacementMicromapNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16183, 11), 403}, // 238 DotProduct in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17695, 27), 461}, // 239 DotProductBFloat16AccVALVE in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17662, 33), 460}, // 240 DotProductFloat16AccFloat16VALVE in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17629, 33), 459}, // 241 DotProductFloat16AccFloat32VALVE in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17722, 32), 462}, // 242 DotProductFloat8AccFloat32VALVE in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16077, 22), 401}, // 243 DotProductInput4x8Bit in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16099, 25), 401}, // 244 DotProductInput4x8BitKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16124, 28), 402}, // 245 DotProductInput4x8BitPacked in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16152, 31), 402}, // 246 DotProductInput4x8BitPackedKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16036, 19), 400}, // 247 DotProductInputAll in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16055, 22), 400}, // 248 DotProductInputAllKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16194, 14), 403}, // 249 DotProductKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7539, 15), 229}, // 250 DrawParameters in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14925, 16), 373}, // 251 ExpectAssumeKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16288, 7), 410}, // 252 FMAKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15155, 20), 380}, // 253 FPFastMathModeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16728, 29), 426}, // 254 FPGAArgumentInterfacesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16757, 28), 426}, // 255 FPGAArgumentInterfacesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15719, 25), 393}, // 256 FPGABufferLocationALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15744, 24), 393}, // 257 FPGABufferLocationINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15487, 28), 388}, // 258 FPGAClusterAttributesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15515, 27), 388}, // 259 FPGAClusterAttributesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16539, 30), 421}, // 260 FPGAClusterAttributesV2ALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16569, 29), 421}, // 261 FPGAClusterAttributesV2INTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15571, 21), 390}, // 262 FPGADSPControlALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15592, 20), 390}, // 263 FPGADSPControlINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15638, 41), 392}, // 264 FPGAInvocationPipeliningAttributesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15679, 40), 392}, // 265 FPGAInvocationPipeliningAttributesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15412, 26), 386}, // 266 FPGAKernelAttributesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16598, 28), 422}, // 267 FPGAKernelAttributesv2INTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16679, 25), 425}, // 268 FPGALatencyControlALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16704, 24), 425}, // 269 FPGALatencyControlINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15345, 23), 384}, // 270 FPGALoopControlsALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15368, 22), 384}, // 271 FPGALoopControlsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15438, 25), 387}, // 272 FPGAMemoryAccessesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15463, 24), 387}, // 273 FPGAMemoryAccessesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15102, 27), 379}, // 274 FPGAMemoryAttributesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15129, 26), 379}, // 275 FPGAMemoryAttributesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16009, 14), 399}, // 276 FPGARegALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16023, 13), 399}, // 277 FPGARegINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16663, 16), 424}, // 278 FPMaxErrorINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9871, 8), 150}, // 279 Float16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9857, 14), 149}, // 280 Float16Buffer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12003, 16), 269}, // 281 Float16ImageAMD in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11052, 10), 223}, // 282 Float4EXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16950, 36), 432}, // 283 Float4MatrixMultiplyAccumulateINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9879, 8), 151}, // 284 Float64 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11042, 10), 222}, // 285 Float6EXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10994, 27), 221}, // 286 Float8CooperativeMatrixEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10984, 10), 220}, // 287 Float8EXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16914, 36), 431}, // 288 Float8MatrixMultiplyAccumulateINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11062, 22), 224}, // 289 Float8UnsignedE8M0EXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16273, 15), 409}, // 290 FloatControls2 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16986, 26), 433}, // 291 FloatConversionsFToFINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17012, 26), 434}, // 292 FloatConversionsFToSINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14721, 23), 363}, // 293 FloatingPointModeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8496, 23), 300}, // 294 FragmentBarycentricKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12431, 22), 300}, // 295 FragmentBarycentricNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8585, 19), 302}, // 296 FragmentDensityEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8306, 24), 296}, // 297 FragmentFullyCoveredEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12041, 16), 271}, // 298 FragmentMaskAMD in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13782, 32), 328}, // 299 FragmentShaderPixelInterlockEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13711, 33), 325}, // 300 FragmentShaderSampleInterlockEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13744, 38), 326}, // 301 FragmentShaderShadingRateInterlockEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7601, 23), 227}, // 302 FragmentShadingRateKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15076, 26), 378}, // 303 FunctionFloatControlINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14767, 22), 365}, // 304 FunctionPointersINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17290, 22), 444}, // 305 FunctionVariantsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10278, 15), 177}, // 306 GenericPointer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6587, 9), 143}, // 307 Geometry in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10028, 18), 164}, // 308 GeometryPointSize in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12359, 28), 291}, // 309 GeometryShaderPassthroughNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10491, 16), 193}, // 310 GeometryStreams in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16815, 36), 429}, // 311 GlobalVariableFPGADecorationsALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16851, 35), 429}, // 312 GlobalVariableFPGADecorationsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16785, 30), 428}, // 313 GlobalVariableHostAccessINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10947, 9), 218}, // 314 GraphARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7119, 16), 200}, // 315 GroupNonUniform in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10630, 26), 202}, // 316 GroupNonUniformArithmetic in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7374, 22), 203}, // 317 GroupNonUniformBallot in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10710, 25), 206}, // 318 GroupNonUniformClustered in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12528, 30), 303}, // 319 GroupNonUniformPartitionedEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12558, 29), 303}, // 320 GroupNonUniformPartitionedNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10735, 20), 207}, // 321 GroupNonUniformQuad in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16248, 25), 408}, // 322 GroupNonUniformRotateKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10656, 23), 204}, // 323 GroupNonUniformShuffle in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10679, 31), 205}, // 324 GroupNonUniformShuffleRelative in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10610, 20), 201}, // 325 GroupNonUniformVote in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17492, 26), 453}, // 326 GroupUniformArithmeticKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9950, 7), 158}, // 327 Groups in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15943, 14), 397}, // 328 IOPipesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15957, 13), 397}, // 329 IOPipesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10347, 8), 183}, // 330 Image1D in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9906, 11), 154}, // 331 ImageBasic in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10369, 12), 186}, // 332 ImageBuffer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10224, 15), 173}, // 333 ImageCubeArray in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12414, 17), 298}, // 334 ImageFootprintNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12019, 22), 270}, // 335 ImageGatherBiasLodAMD in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10046, 20), 165}, // 336 ImageGatherExtended in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11974, 29), 268}, // 337 ImageGatherExtendedModesQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11952, 22), 267}, // 338 ImageGatherLinearQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10381, 13), 187}, // 339 ImageMSArray in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9932, 12), 156}, // 340 ImageMipmap in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10422, 11), 189}, // 341 ImageQuery in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9917, 15), 155}, // 342 ImageReadWrite in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12057, 21), 273}, // 343 ImageReadWriteLodAMD in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10256, 10), 175}, // 344 ImageRect in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14789, 24), 366}, // 345 IndirectReferencesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10298, 16), 179}, // 346 InputAttachment in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12673, 36), 306}, // 347 InputAttachmentArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12709, 39), 306}, // 348 InputAttachmentArrayDynamicIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13214, 39), 313}, // 349 InputAttachmentArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13253, 42), 313}, // 350 InputAttachmentArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10000, 6), 162}, // 351 Int16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17411, 18), 449}, // 352 Int16AtomicsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12136, 27), 279}, // 353 Int4CooperativeMatrixINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12122, 14), 278}, // 354 Int4TypeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9887, 6), 152}, // 355 Int64 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9893, 13), 153}, // 356 Int64Atomics in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12078, 14), 274}, // 357 Int64ImageEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10293, 5), 178}, // 358 Int8 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14744, 23), 364}, // 359 IntegerFunctions2INTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10451, 22), 191}, // 360 InterpolationFunction in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17754, 17), 463}, // 361 IntrinsicSAMSUNG in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6278, 7), 147}, // 362 Kernel in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15390, 22), 385}, // 363 KernelAttributesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9840, 8), 146}, // 364 Linkage in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9971, 15), 160}, // 365 LiteralSampler in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16377, 20), 414}, // 366 LongCompositesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14124, 14), 343}, // 367 LongVectorEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15542, 15), 389}, // 368 LoopFuseALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15557, 14), 389}, // 369 LoopFuseINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11084, 10), 225}, // 370 MXInt8EXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17545, 25), 455}, // 371 MaskedGatherScatterINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9833, 7), 141}, // 372 Matrix in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15612, 26), 391}, // 373 MemoryAccessAliasingINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6650, 15), 299}, // 374 MeshShadingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6636, 14), 297}, // 375 MeshShadingNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10330, 7), 181}, // 376 MinLod in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7658, 10), 239}, // 377 MultiView in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6738, 14), 196}, // 378 MultiViewport in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11929, 23), 266}, // 379 MultipleWaitQueuesQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10585, 13), 198}, // 380 NamedBarrier in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16397, 11), 415}, // 381 OptNoneEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16408, 13), 415}, // 382 OptNoneINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17481, 11), 452}, // 383 PauseINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8248, 20), 295}, // 384 PerViewAttributesNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6472, 31), 321}, // 385 PhysicalStorageBufferAddresses in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13569, 34), 321}, // 386 PhysicalStorageBufferAddressesEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10598, 12), 199}, // 387 PipeStorage in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9944, 6), 157}, // 388 Pipes in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12255, 16), 286}, // 389 PoisonFreezeKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17361, 18), 447}, // 390 PredicatedIOINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14104, 20), 342}, // 391 PushConstantBanksNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12107, 15), 277}, // 392 QuadControlKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14086, 18), 339}, // 393 RawAccessChainsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9742, 15), 404}, // 394 RayCullMaskKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11680, 12), 253}, // 395 RayQueryKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12286, 44), 289}, // 396 RayQueryMultiLevelAccelerationStructureAMDX in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14019, 25), 335}, // 397 RayQueryPositionFetchKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11657, 23), 252}, // 398 RayQueryProvisionalKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9689, 41), 352}, // 399 RayTracingClusterAccelerationStructureNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9261, 33), 338}, // 400 RayTracingDisplacementMicromapNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6622, 14), 256}, // 401 RayTracingKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9443, 39), 341}, // 402 RayTracingLinearSweptSpheresGeometryNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9147, 23), 318}, // 403 RayTracingMotionBlurNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8085, 46), 288}, // 404 RayTracingMultiLevelAccelerationStructureAMDX in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6609, 13), 317}, // 405 RayTracingNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13919, 29), 331}, // 406 RayTracingOpacityMicromapEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16295, 42), 411}, // 407 RayTracingOpacityMicromapExecutionModeKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13890, 29), 331}, // 408 RayTracingOpacityMicromapKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9200, 27), 316}, // 409 RayTracingPositionFetchKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13666, 25), 323}, // 410 RayTracingProvisionalKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9404, 28), 340}, // 411 RayTracingSpheresGeometryNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11711, 32), 255}, // 412 RayTraversalPrimitiveCullingKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17589, 20), 457}, // 413 RegisterLimitsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16208, 24), 406}, // 414 ReplicatedCompositesEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14700, 21), 362}, // 415 RoundToInfinityINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17458, 23), 451}, // 416 RoundedDivideSqrtINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11625, 16), 250}, // 417 RoundingModeRTE in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11641, 16), 251}, // 418 RoundingModeRTZ in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15884, 30), 396}, // 419 RuntimeAlignedAttributeALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15914, 29), 396}, // 420 RuntimeAlignedAttributeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12624, 23), 305}, // 421 RuntimeDescriptorArray in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12647, 26), 305}, // 422 RuntimeDescriptorArrayEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12330, 29), 290}, // 423 SampleMaskOverrideCoverageNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11460, 28), 243}, // 424 SampleMaskPostDepthCoverage in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6868, 18), 174}, // 425 SampleRateShading in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10337, 10), 182}, // 426 Sampled1D in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10355, 14), 185}, // 427 SampledBuffer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10239, 17), 184}, // 428 SampledCubeArray in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10124, 33), 168}, // 429 SampledImageArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12987, 36), 310}, // 430 SampledImageArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13023, 39), 310}, // 431 SampledImageArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10266, 12), 176}, // 432 SampledRect in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6512, 7), 142}, // 433 Shader in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14138, 23), 344}, // 434 Shader64BitIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12092, 15), 275}, // 435 ShaderClockKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7981, 18), 276}, // 436 ShaderEnqueueAMDX in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13974, 27), 333}, // 437 ShaderInvocationReorderEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13948, 26), 332}, // 438 ShaderInvocationReorderNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6684, 12), 208}, // 439 ShaderLayer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12587, 17), 304}, // 440 ShaderNonUniform in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12604, 20), 304}, // 441 ShaderNonUniformEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9515, 19), 327}, // 442 ShaderSMBuiltinsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8187, 19), 294}, // 443 ShaderStereoViewNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6752, 20), 209}, // 444 ShaderViewportIndex in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6696, 28), 292}, // 445 ShaderViewportIndexLayerEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12387, 27), 292}, // 446 ShaderViewportIndexLayerNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8146, 21), 293}, // 447 ShaderViewportMaskNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12514, 14), 302}, // 448 ShadingRateNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11600, 25), 249}, // 449 SignedZeroInfNanPreserve in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10314, 16), 180}, // 450 SparseResidency in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17269, 21), 443}, // 451 SpecConditionalINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16486, 16), 419}, // 452 SplitBarrierEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16502, 18), 419}, // 453 SplitBarrierINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7935, 17), 272}, // 454 StencilExportEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11248, 25), 234}, // 455 StorageBuffer16BitAccess in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11488, 24), 244}, // 456 StorageBuffer8BitAccess in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10157, 34), 169}, // 457 StorageBufferArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13062, 37), 311}, // 458 StorageBufferArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13099, 40), 311}, // 459 StorageBufferArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10191, 33), 170}, // 460 StorageImageArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13139, 36), 312}, // 461 StorageImageArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13175, 39), 312}, // 462 StorageImageArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10394, 28), 188}, // 463 StorageImageExtendedFormats in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10066, 24), 166}, // 464 StorageImageMultisample in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10507, 30), 194}, // 465 StorageImageReadWithoutFormat in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10537, 31), 195}, // 466 StorageImageWriteWithoutFormat in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11375, 21), 237}, // 467 StorageInputOutput16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11353, 22), 236}, // 468 StoragePushConstant16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11546, 21), 246}, // 469 StoragePushConstant8 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10870, 37), 216}, // 470 StorageTensorArrayDynamicIndexingARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10907, 40), 217}, // 471 StorageTensorArrayNonUniformIndexingARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12829, 39), 308}, // 472 StorageTexelBufferArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12868, 42), 308}, // 473 StorageTexelBufferArrayDynamicIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13382, 42), 315}, // 474 StorageTexelBufferArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13424, 45), 315}, // 475 StorageTexelBufferArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11336, 17), 235}, // 476 StorageUniform16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11273, 28), 234}, // 477 StorageUniformBufferBlock16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17088, 23), 437}, // 478 Subgroup2DBlockIOINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17111, 30), 438}, // 479 Subgroup2DBlockTransformINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17141, 30), 439}, // 480 Subgroup2DBlockTransposeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15012, 39), 376}, // 481 SubgroupAvcMotionEstimationChromaINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14941, 33), 374}, // 482 SubgroupAvcMotionEstimationINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14974, 38), 375}, // 483 SubgroupAvcMotionEstimationIntraINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7135, 18), 228}, // 484 SubgroupBallotKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16886, 28), 430}, // 485 SubgroupBitcastShuffleINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14616, 27), 359}, // 486 SubgroupBufferBlockIOINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17038, 28), 435}, // 487 SubgroupBufferPrefetchINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10568, 17), 197}, // 488 SubgroupDispatch in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14643, 26), 360}, // 489 SubgroupImageBlockIOINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14669, 31), 361}, // 490 SubgroupImageMediaBlockIOINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17171, 38), 440}, // 491 SubgroupMatrixMultiplyAccumulateINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14595, 21), 358}, // 492 SubgroupShuffleINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11886, 17), 264}, // 493 SubgroupSizeQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11232, 16), 233}, // 494 SubgroupVoteKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16626, 19), 423}, // 495 TaskSequenceALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16645, 18), 423}, // 496 TaskSequenceINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14494, 19), 354}, // 497 TensorAddressingNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17518, 27), 454}, // 498 TensorFloat32RoundingINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10859, 11), 215}, // 499 TensorsARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17209, 28), 441}, // 500 TernaryBitwiseFunctionINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6596, 13), 144}, // 501 Tessellation in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10006, 22), 163}, // 502 TessellationPointSize in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11844, 23), 262}, // 503 TextureBlockMatch2QCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11790, 22), 259}, // 504 TextureBlockMatchQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11769, 21), 258}, // 505 TextureBoxFilterQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11743, 26), 257}, // 506 TextureSampleWeightedQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10773, 28), 212}, // 507 TileImageColorReadAccessEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10801, 28), 213}, // 508 TileImageDepthReadAccessEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10829, 30), 214}, // 509 TileImageStencilReadAccessEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7698, 16), 260}, // 510 TileShadingQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10473, 18), 192}, // 511 TransformFeedback in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15837, 24), 395}, // 512 USMStorageClassesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15861, 23), 395}, // 513 USMStorageClassesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11301, 35), 235}, // 514 UniformAndStorageBuffer16BitAccess in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11512, 34), 245}, // 515 UniformAndStorageBuffer8BitAccess in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10090, 34), 167}, // 516 UniformBufferArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12910, 37), 309}, // 517 UniformBufferArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12947, 40), 309}, // 518 UniformBufferArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10755, 18), 210}, // 519 UniformDecoration in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12748, 39), 307}, // 520 UniformTexelBufferArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12787, 42), 307}, // 521 UniformTexelBufferArrayDynamicIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13295, 42), 314}, // 522 UniformTexelBufferArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13337, 45), 314}, // 523 UniformTexelBufferArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15315, 30), 383}, // 524 UnstructuredLoopControlsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11692, 19), 254}, // 525 UntypedPointersKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17237, 32), 442}, // 526 UntypedVariableLengthArrayINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15051, 25), 377}, // 527 VariableLengthArrayINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11426, 17), 241}, // 528 VariablePointers in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11396, 30), 240}, // 529 VariablePointersStorageBuffer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9848, 9), 148}, // 530 Vector16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14910, 15), 372}, // 531 VectorAnyINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14891, 19), 371}, // 532 VectorComputeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11903, 26), 265}, // 533 VectorImageOperationsQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13469, 18), 319}, // 534 VulkanMemoryModel in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13508, 29), 320}, // 535 VulkanMemoryModelDeviceScope in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13537, 32), 320}, // 536 VulkanMemoryModelDeviceScopeKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13487, 21), 319}, // 537 VulkanMemoryModelKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12271, 15), 287}, // 538 WeakLinkageAMD in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11188, 44), 232}, // 539 WorkgroupMemoryExplicitLayout16BitAccessKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11145, 43), 231}, // 540 WorkgroupMemoryExplicitLayout8BitAccessKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11112, 33), 230}, // 541 WorkgroupMemoryExplicitLayoutKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17783, 8), 465}, // 542 Address in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17791, 8), 466}, // 543 Boolean in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17799, 6), 467}, // 544 Float in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17805, 7), 468}, // 545 Signed in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17812, 11), 469}, // 546 SignedChar in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17823, 9), 470}, // 547 Unsigned in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17832, 13), 471}, // 548 UnsignedChar in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17771, 12), 464}, // 549 Unspecified in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17845, 6), 472}, // 550 Class in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17851, 10), 473}, // 551 Structure in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17861, 6), 474}, // 552 Union in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17882, 20), 476}, // 553 ImportedDeclaration in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY
  {IR(17867, 15), 475}, // 554 ImportedModule in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY
  {IR(17991, 15), 484}, // 555 FlagArtificial in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18006, 13), 485}, // 556 FlagExplicit in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17979, 12), 483}, // 557 FlagFwdDecl in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18069, 21), 489}, // 558 FlagIndirectVariable in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17962, 17), 482}, // 559 FlagIsDefinition in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18146, 16), 493}, // 560 FlagIsEnumClass in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17950, 12), 481}, // 561 FlagIsLocal in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18130, 16), 492}, // 562 FlagIsOptimized in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17923, 14), 479}, // 563 FlagIsPrivate in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17907, 16), 478}, // 564 FlagIsProtected in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17937, 13), 480}, // 565 FlagIsPublic in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18090, 20), 490}, // 566 FlagLValueReference in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18034, 18), 487}, // 567 FlagObjectPointer in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18019, 15), 486}, // 568 FlagPrototyped in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18110, 20), 491}, // 569 FlagRValueReference in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18052, 17), 488}, // 570 FlagStaticMember in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18182, 24), 495}, // 571 FlagTypePassByReference in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18162, 20), 494}, // 572 FlagTypePassByValue in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17902, 5), 477}, // 573 None in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(18267, 9), 500}, // 574 BitPiece in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(18299, 7), 504}, // 575 Constu in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(18206, 6), 496}, // 576 Deref in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(18306, 9), 505}, // 577 Fragment in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(18217, 6), 498}, // 578 Minus in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(18212, 5), 497}, // 579 Plus in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(18256, 11), 499}, // 580 PlusUconst in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(18288, 11), 503}, // 581 StackValue in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(18276, 5), 501}, // 582 Swap in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(18281, 7), 502}, // 583 Xderef in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(18351, 11), 509}, // 584 AtomicType in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(18315, 10), 506}, // 585 ConstType in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(18338, 13), 508}, // 586 RestrictType in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(18325, 13), 507}, // 587 VolatileType in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(18362, 11), 510}, // 588 Float16EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18373, 10), 510}, // 589 Float16NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18383, 11), 511}, // 590 Float32EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18394, 10), 511}, // 591 Float32NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18404, 11), 512}, // 592 Float64EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18415, 10), 512}, // 593 Float64NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18751, 13), 523}, // 594 FloatE4M3EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18764, 12), 523}, // 595 FloatE4M3NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18776, 13), 524}, // 596 FloatE5M2EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18789, 12), 524}, // 597 FloatE5M2NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18452, 15), 514}, // 598 SignedInt16EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18467, 14), 514}, // 599 SignedInt16NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18481, 15), 515}, // 600 SignedInt32EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18496, 14), 515}, // 601 SignedInt32NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18510, 15), 516}, // 602 SignedInt64EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18525, 14), 516}, // 603 SignedInt64NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18425, 14), 513}, // 604 SignedInt8EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18439, 13), 513}, // 605 SignedInt8NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18669, 20), 521}, // 606 SignedInt8PackedEXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18689, 19), 521}, // 607 SignedInt8PackedNV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18570, 17), 518}, // 608 UnsignedInt16EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18587, 16), 518}, // 609 UnsignedInt16NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18603, 17), 519}, // 610 UnsignedInt32EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18620, 16), 519}, // 611 UnsignedInt32NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18636, 17), 520}, // 612 UnsignedInt64EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18653, 16), 520}, // 613 UnsignedInt64NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18539, 16), 517}, // 614 UnsignedInt8EXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18555, 15), 517}, // 615 UnsignedInt8NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18708, 22), 522}, // 616 UnsignedInt8PackedEXT in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18730, 21), 522}, // 617 UnsignedInt8PackedNV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18853, 28), 528}, // 618 ColumnBlockedInterleavedARM in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {IR(18813, 15), 526}, // 619 ColumnMajorKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {IR(18828, 25), 527}, // 620 RowBlockedInterleavedARM in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {IR(18801, 12), 525}, // 621 RowMajorKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {IR(18889, 27), 530}, // 622 MatrixASignedComponentsKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(18916, 27), 531}, // 623 MatrixBSignedComponentsKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(18943, 27), 532}, // 624 MatrixCSignedComponentsKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(18970, 32), 533}, // 625 MatrixResultSignedComponentsKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(18881, 8), 529}, // 626 NoneKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(19002, 26), 534}, // 627 SaturatingAccumulationKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(19039, 4), 537}, // 628 2x2 in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {IR(19032, 7), 536}, // 629 Column in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {IR(19028, 4), 535}, // 630 Row in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {IR(19043, 11), 538}, // 631 MatrixAKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {IR(19065, 21), 540}, // 632 MatrixAccumulatorKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {IR(19054, 11), 539}, // 633 MatrixBKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {IR(19109, 15), 542}, // 634 ColumnMajorEXT in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(19124, 14), 542}, // 635 ColumnMajorNV in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(19138, 22), 543}, // 636 InferencingOptimalEXT in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(19160, 21), 543}, // 637 InferencingOptimalNV in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(19086, 12), 541}, // 638 RowMajorEXT in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(19098, 11), 541}, // 639 RowMajorNV in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(19181, 19), 544}, // 640 TrainingOptimalEXT in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(19200, 18), 544}, // 641 TrainingOptimalNV in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(17783, 8), 546}, // 642 Address in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17791, 8), 547}, // 643 Boolean in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17799, 6), 548}, // 644 Float in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17805, 7), 549}, // 645 Signed in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17812, 11), 550}, // 646 SignedChar in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17823, 9), 551}, // 647 Unsigned in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17832, 13), 552}, // 648 UnsignedChar in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17771, 12), 545}, // 649 Unspecified in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17845, 6), 553}, // 650 Class in SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {IR(17851, 10), 554}, // 651 Structure in SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {IR(17861, 6), 555}, // 652 Union in SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {IR(17991, 15), 563}, // 653 FlagArtificial in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(18006, 13), 564}, // 654 FlagExplicit in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17979, 12), 562}, // 655 FlagFwdDecl in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(18069, 21), 568}, // 656 FlagIndirectVariable in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17962, 17), 561}, // 657 FlagIsDefinition in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17950, 12), 560}, // 658 FlagIsLocal in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(18130, 16), 571}, // 659 FlagIsOptimized in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17923, 14), 558}, // 660 FlagIsPrivate in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17907, 16), 557}, // 661 FlagIsProtected in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17937, 13), 559}, // 662 FlagIsPublic in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(18090, 20), 569}, // 663 FlagLValueReference in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(18034, 18), 566}, // 664 FlagObjectPointer in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(18019, 15), 565}, // 665 FlagPrototyped in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(18110, 20), 570}, // 666 FlagRValueReference in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(18052, 17), 567}, // 667 FlagStaticMember in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17902, 5), 556}, // 668 None in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(18267, 9), 576}, // 669 BitPiece in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(18299, 7), 580}, // 670 Constu in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(18206, 6), 572}, // 671 Deref in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(18217, 6), 574}, // 672 Minus in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(18212, 5), 573}, // 673 Plus in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(18256, 11), 575}, // 674 PlusUconst in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(18288, 11), 579}, // 675 StackValue in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(18276, 5), 577}, // 676 Swap in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(18281, 7), 578}, // 677 Xderef in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(18315, 10), 581}, // 678 ConstType in SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {IR(18338, 13), 583}, // 679 RestrictType in SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {IR(18325, 13), 582}, // 680 VolatileType in SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {IR(21968, 16), 705}, // 681 AliasScopeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19427, 8), 603}, // 682 Aliased in SPV_OPERAND_TYPE_DECORATION
  {IR(20588, 15), 659}, // 683 AliasedPointer in SPV_OPERAND_TYPE_DECORATION
  {IR(20603, 18), 659}, // 684 AliasedPointerEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(19905, 10), 627}, // 685 Alignment in SPV_OPERAND_TYPE_DECORATION
  {IR(19949, 12), 629}, // 686 AlignmentId in SPV_OPERAND_TYPE_DECORATION
  {IR(19278, 12), 590}, // 687 ArrayStride in SPV_OPERAND_TYPE_DECORATION
  {IR(20329, 17), 646}, // 688 ArrayStrideIdEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(21518, 15), 693}, // 689 BankBitsALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21533, 14), 693}, // 690 BankBitsINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20697, 7), 663}, // 691 BankNV in SPV_OPERAND_TYPE_DECORATION
  {IR(21231, 16), 686}, // 692 BankwidthALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21247, 15), 686}, // 693 BankwidthINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19582, 8), 616}, // 694 Binding in SPV_OPERAND_TYPE_DECORATION
  {IR(20722, 16), 665}, // 695 BindlessImageNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20704, 18), 664}, // 696 BindlessSamplerNV in SPV_OPERAND_TYPE_DECORATION
  {IR(19242, 6), 586}, // 697 Block in SPV_OPERAND_TYPE_DECORATION
  {IR(20089, 22), 636}, // 698 BlockMatchSamplerQCOM in SPV_OPERAND_TYPE_DECORATION
  {IR(20067, 22), 635}, // 699 BlockMatchTextureQCOM in SPV_OPERAND_TYPE_DECORATION
  {IR(20753, 13), 667}, // 700 BoundImageNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20738, 15), 666}, // 701 BoundSamplerNV in SPV_OPERAND_TYPE_DECORATION
  {IR(19248, 12), 587}, // 702 BufferBlock in SPV_OPERAND_TYPE_DECORATION
  {IR(22128, 21), 710}, // 703 BufferLocationALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22149, 20), 710}, // 704 BufferLocationINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19359, 8), 595}, // 705 BuiltIn in SPV_OPERAND_TYPE_DECORATION
  {IR(21687, 20), 698}, // 706 BurstCoalesceALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21707, 19), 698}, // 707 BurstCoalesceINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19325, 8), 594}, // 708 CPacked in SPV_OPERAND_TYPE_DECORATION
  {IR(23375, 22), 733}, // 709 CacheControlLoadINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(23434, 23), 734}, // 710 CacheControlStoreINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21726, 16), 699}, // 711 CacheSizeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21742, 15), 699}, // 712 CacheSizeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19392, 9), 599}, // 713 Centroid in SPV_OPERAND_TYPE_DECORATION
  {IR(20836, 13), 671}, // 714 ClobberINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19453, 9), 606}, // 715 Coherent in SPV_OPERAND_TYPE_DECORATION
  {IR(19269, 9), 589}, // 716 ColMajor in SPV_OPERAND_TYPE_DECORATION
  {IR(19566, 10), 614}, // 717 Component in SPV_OPERAND_TYPE_DECORATION
  {IR(23322, 17), 732}, // 718 ConditionalINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22551, 28), 720}, // 719 ConduitKernelArgumentALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22579, 27), 720}, // 720 ConduitKernelArgumentINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19444, 9), 605}, // 721 Constant in SPV_OPERAND_TYPE_DECORATION
  {IR(20766, 30), 668}, // 722 CooperativeMatrixTransposeEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(20982, 14), 678}, // 723 CounterBuffer in SPV_OPERAND_TYPE_DECORATION
  {IR(19590, 14), 617}, // 724 DescriptorSet in SPV_OPERAND_TYPE_DECORATION
  {IR(21757, 29), 700}, // 725 DontStaticallyCoalesceALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21786, 28), 700}, // 726 DontStaticallyCoalesceINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21340, 17), 689}, // 727 DoublepumpALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21357, 16), 689}, // 728 DoublepumpINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20111, 18), 637}, // 729 ExplicitInterpAMD in SPV_OPERAND_TYPE_DECORATION
  {IR(19775, 15), 623}, // 730 FPFastMathMode in SPV_OPERAND_TYPE_DECORATION
  {IR(22413, 26), 717}, // 731 FPMaxErrorDecorationINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19725, 15), 622}, // 732 FPRoundingMode in SPV_OPERAND_TYPE_DECORATION
  {IR(19381, 5), 597}, // 733 Flat in SPV_OPERAND_TYPE_DECORATION
  {IR(21547, 21), 694}, // 734 ForcePow2DepthALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21568, 20), 694}, // 735 ForcePow2DepthINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19677, 14), 621}, // 736 FuncParamAttr in SPV_OPERAND_TYPE_DECORATION
  {IR(20893, 21), 674}, // 737 FuncParamIOKindINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21124, 24), 682}, // 738 FunctionDenormModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22242, 31), 712}, // 739 FunctionFloatingPointModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21067, 26), 681}, // 740 FunctionRoundingModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21878, 26), 703}, // 741 FuseLoopsInFunctionALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21904, 25), 703}, // 742 FuseLoopsInFunctionINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19314, 11), 593}, // 743 GLSLPacked in SPV_OPERAND_TYPE_DECORATION
  {IR(19303, 11), 592}, // 744 GLSLShared in SPV_OPERAND_TYPE_DECORATION
  {IR(20956, 26), 677}, // 745 GlobalVariableOffsetINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20666, 31), 662}, // 746 HitObjectShaderRecordBufferEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(20636, 30), 661}, // 747 HitObjectShaderRecordBufferNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20996, 24), 678}, // 748 HlslCounterBufferGOOGLE in SPV_OPERAND_TYPE_DECORATION
  {IR(21033, 19), 679}, // 749 HlslSemanticGOOGLE in SPV_OPERAND_TYPE_DECORATION
  {IR(23173, 16), 729}, // 750 HostAccessINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22169, 20), 711}, // 751 IOPipeStorageALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22189, 19), 711}, // 752 IOPipeStorageINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(23265, 29), 731}, // 753 ImplementInRegisterMapALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(23294, 28), 731}, // 754 ImplementInRegisterMapINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19576, 6), 615}, // 755 Index in SPV_OPERAND_TYPE_DECORATION
  {IR(23236, 15), 730}, // 756 InitModeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(23251, 14), 730}, // 757 InitModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21997, 25), 707}, // 758 InitiationIntervalALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22022, 24), 707}, // 759 InitiationIntervalINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19884, 21), 626}, // 760 InputAttachmentIndex in SPV_OPERAND_TYPE_DECORATION
  {IR(17754, 17), 735}, // 761 IntrinsicSAMSUNG in SPV_OPERAND_TYPE_DECORATION
  {IR(19408, 10), 601}, // 762 Invariant in SPV_OPERAND_TYPE_DECORATION
  {IR(22490, 31), 719}, // 763 LatencyControlConstraintALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22521, 30), 719}, // 764 LatencyControlConstraintINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22439, 26), 718}, // 765 LatencyControlLabelALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22465, 25), 718}, // 766 LatencyControlLabelINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19852, 18), 624}, // 767 LinkageAttributes in SPV_OPERAND_TYPE_DECORATION
  {IR(19557, 9), 613}, // 768 Location in SPV_OPERAND_TYPE_DECORATION
  {IR(22669, 34), 722}, // 769 MMHostInterfaceAddressWidthALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22703, 33), 722}, // 770 MMHostInterfaceAddressWidthINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22736, 31), 723}, // 771 MMHostInterfaceDataWidthALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22767, 30), 723}, // 772 MMHostInterfaceDataWidthINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22797, 29), 724}, // 773 MMHostInterfaceLatencyALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22826, 28), 724}, // 774 MMHostInterfaceLatencyINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22957, 30), 726}, // 775 MMHostInterfaceMaxBurstALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22987, 29), 726}, // 776 MMHostInterfaceMaxBurstINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22888, 35), 725}, // 777 MMHostInterfaceReadWriteModeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22923, 34), 725}, // 778 MMHostInterfaceReadWriteModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(23016, 33), 727}, // 779 MMHostInterfaceWaitRequestALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(23049, 32), 727}, // 780 MMHostInterfaceWaitRequestINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21929, 20), 704}, // 781 MathOpDSPModeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21949, 19), 704}, // 782 MathOpDSPModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19290, 13), 591}, // 783 MatrixStride in SPV_OPERAND_TYPE_DECORATION
  {IR(19915, 14), 628}, // 784 MaxByteOffset in SPV_OPERAND_TYPE_DECORATION
  {IR(19961, 16), 630}, // 785 MaxByteOffsetId in SPV_OPERAND_TYPE_DECORATION
  {IR(22046, 21), 708}, // 786 MaxConcurrencyALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22067, 20), 708}, // 787 MaxConcurrencyINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21262, 23), 687}, // 788 MaxPrivateCopiesALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21285, 22), 687}, // 789 MaxPrivateCopiesINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21373, 20), 690}, // 790 MaxReplicatesALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21393, 19), 690}, // 791 MaxReplicatesINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22333, 18), 715}, // 792 MediaBlockIOINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20621, 15), 660}, // 793 MemberOffsetNV in SPV_OPERAND_TYPE_DECORATION
  {IR(21177, 13), 684}, // 794 MemoryALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21190, 12), 684}, // 795 MemoryINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21453, 12), 692}, // 796 MergeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21465, 11), 692}, // 797 MergeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21984, 13), 706}, // 798 NoAliasINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19870, 14), 625}, // 799 NoContraction in SPV_OPERAND_TYPE_DECORATION
  {IR(19367, 14), 596}, // 800 NoPerspective in SPV_OPERAND_TYPE_DECORATION
  {IR(20021, 13), 632}, // 801 NoSignedWrap in SPV_OPERAND_TYPE_DECORATION
  {IR(20034, 15), 633}, // 802 NoUnsignedWrap in SPV_OPERAND_TYPE_DECORATION
  {IR(20161, 20), 639}, // 803 NodeMaxPayloadsAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(20129, 32), 638}, // 804 NodeSharesPayloadLimitsWithAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(19474, 12), 608}, // 805 NonReadable in SPV_OPERAND_TYPE_DECORATION
  {IR(20528, 11), 657}, // 806 NonUniform in SPV_OPERAND_TYPE_DECORATION
  {IR(20539, 14), 657}, // 807 NonUniformEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(19462, 12), 607}, // 808 NonWritable in SPV_OPERAND_TYPE_DECORATION
  {IR(21202, 15), 685}, // 809 NumbanksALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21217, 14), 685}, // 810 NumbanksINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19604, 7), 618}, // 811 Offset in SPV_OPERAND_TYPE_DECORATION
  {IR(20346, 12), 647}, // 812 OffsetIdEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(20372, 19), 649}, // 813 OverrideCoverageNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20391, 14), 650}, // 814 PassthroughNV in SPV_OPERAND_TYPE_DECORATION
  {IR(19386, 6), 598}, // 815 Patch in SPV_OPERAND_TYPE_DECORATION
  {IR(20301, 28), 645}, // 816 PayloadDispatchIndirectAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(20276, 25), 644}, // 817 PayloadNodeArraySizeAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(20224, 25), 642}, // 818 PayloadNodeBaseIndexAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(20204, 20), 641}, // 819 PayloadNodeNameAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(20249, 27), 643}, // 820 PayloadNodeSparseArrayAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(20452, 16), 653}, // 821 PerPrimitiveEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(20468, 15), 653}, // 822 PerPrimitiveNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20493, 10), 655}, // 823 PerTaskNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20503, 13), 656}, // 824 PerVertexKHR in SPV_OPERAND_TYPE_DECORATION
  {IR(20516, 12), 656}, // 825 PerVertexNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20483, 10), 654}, // 826 PerViewNV in SPV_OPERAND_TYPE_DECORATION
  {IR(22087, 21), 709}, // 827 PipelineEnableALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22108, 20), 709}, // 828 PipelineEnableINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21814, 15), 701}, // 829 PrefetchALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21829, 14), 701}, // 830 PrefetchINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20810, 26), 670}, // 831 ReferencedIndirectlyINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21148, 15), 683}, // 832 RegisterALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21163, 14), 683}, // 833 RegisterINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22606, 32), 721}, // 834 RegisterMapKernelArgumentALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22638, 31), 721}, // 835 RegisterMapKernelArgumentINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19218, 17), 584}, // 836 RelaxedPrecision in SPV_OPERAND_TYPE_DECORATION
  {IR(19418, 9), 602}, // 837 Restrict in SPV_OPERAND_TYPE_DECORATION
  {IR(20553, 16), 658}, // 838 RestrictPointer in SPV_OPERAND_TYPE_DECORATION
  {IR(20569, 19), 658}, // 839 RestrictPointerEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(19260, 9), 588}, // 840 RowMajor in SPV_OPERAND_TYPE_DECORATION
  {IR(20796, 14), 669}, // 841 SIMTCallINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19401, 7), 600}, // 842 Sample in SPV_OPERAND_TYPE_DECORATION
  {IR(19530, 20), 611}, // 843 SaturatedConversion in SPV_OPERAND_TYPE_DECORATION
  {IR(19977, 44), 631}, // 844 SaturatedToLargestFloat8NormalConversionEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(20424, 28), 652}, // 845 SecondaryViewportRelativeNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20849, 17), 672}, // 846 SideEffectsINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21412, 21), 691}, // 847 SimpleDualPortALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21433, 20), 691}, // 848 SimpleDualPortINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22273, 25), 713}, // 849 SingleElementVectorINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21307, 17), 688}, // 850 SinglepumpALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21324, 16), 688}, // 851 SinglepumpINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19235, 7), 585}, // 852 SpecId in SPV_OPERAND_TYPE_DECORATION
  {IR(23081, 27), 728}, // 853 StableKernelArgumentALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(23108, 26), 728}, // 854 StableKernelArgumentINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20941, 15), 676}, // 855 StackCallINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21843, 18), 702}, // 856 StallEnableALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21861, 17), 702}, // 857 StallEnableINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22351, 16), 716}, // 858 StallFreeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22367, 15), 716}, // 859 StallFreeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19550, 7), 612}, // 860 Stream in SPV_OPERAND_TYPE_DECORATION
  {IR(21588, 17), 695}, // 861 StridesizeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21605, 16), 695}, // 862 StridesizeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20181, 23), 640}, // 863 TrackFinishWritingAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(21650, 19), 697}, // 864 TrueDualPortALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21669, 18), 697}, // 865 TrueDualPortINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20358, 14), 648}, // 866 UTFEncodedKHR in SPV_OPERAND_TYPE_DECORATION
  {IR(19486, 8), 609}, // 867 Uniform in SPV_OPERAND_TYPE_DECORATION
  {IR(19520, 10), 610}, // 868 UniformId in SPV_OPERAND_TYPE_DECORATION
  {IR(21020, 13), 679}, // 869 UserSemantic in SPV_OPERAND_TYPE_DECORATION
  {IR(21052, 15), 680}, // 870 UserTypeGOOGLE in SPV_OPERAND_TYPE_DECORATION
  {IR(22298, 35), 714}, // 871 VectorComputeCallableFunctionINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20914, 27), 675}, // 872 VectorComputeFunctionINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20866, 27), 673}, // 873 VectorComputeVariableINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20405, 19), 651}, // 874 ViewportRelativeNV in SPV_OPERAND_TYPE_DECORATION
  {IR(19435, 9), 604}, // 875 Volatile in SPV_OPERAND_TYPE_DECORATION
  {IR(20049, 18), 634}, // 876 WeightTextureQCOM in SPV_OPERAND_TYPE_DECORATION
  {IR(21621, 15), 696}, // 877 WordsizeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21636, 14), 696}, // 878 WordsizeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19611, 10), 619}, // 879 XfbBuffer in SPV_OPERAND_TYPE_DECORATION
  {IR(19621, 10), 620}, // 880 XfbStride in SPV_OPERAND_TYPE_DECORATION
  {IR(23457, 3), 736}, // 881 1D in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(23460, 3), 737}, // 882 2D in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(23463, 3), 738}, // 883 3D in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(23476, 7), 741}, // 884 Buffer in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(23466, 5), 739}, // 885 Cube in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(23471, 5), 740}, // 886 Rect in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(23483, 12), 742}, // 887 SubpassData in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(23495, 17), 743}, // 888 TileImageDataEXT in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(24655, 20), 813}, // 889 ArithmeticPoisonKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24349, 15), 798}, // 890 CoalescingAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23938, 15), 774}, // 891 ContractionOff in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(11582, 18), 788}, // 892 DenormFlushToZero in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(11567, 15), 787}, // 893 DenormPreserve in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23708, 13), 757}, // 894 DepthGreater in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23721, 10), 758}, // 895 DepthLess in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23693, 15), 756}, // 896 DepthReplacing in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23731, 15), 759}, // 897 DepthUnchanged in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24790, 25), 817}, // 898 DerivativeGroupLinearKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24815, 24), 817}, // 899 DerivativeGroupLinearNV in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24743, 24), 816}, // 900 DerivativeGroupQuadsKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24767, 23), 816}, // 901 DerivativeGroupQuadsNV in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24297, 29), 796}, // 902 EarlyAndLateFragmentTestsAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23660, 19), 753}, // 903 EarlyFragmentTests in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25300, 18), 837}, // 904 FPFastMathDefault in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23965, 10), 776}, // 905 Finalizer in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25115, 26), 829}, // 906 FloatingPointModeALTINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25141, 27), 830}, // 907 FloatingPointModeIEEEINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23953, 12), 775}, // 908 Initializer in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23782, 11), 763}, // 909 InputLines in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23793, 20), 764}, // 910 InputLinesAdjacency in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23770, 12), 762}, // 911 InputPoints in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23823, 24), 766}, // 912 InputTrianglesAdjacency in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23512, 12), 744}, // 913 Invocations in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24364, 15), 799}, // 914 IsApiEntryAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23853, 9), 768}, // 915 Isolines in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23746, 10), 760}, // 916 LocalSize in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23756, 14), 761}, // 917 LocalSizeHint in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24033, 16), 781}, // 918 LocalSizeHintId in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24021, 12), 780}, // 919 LocalSizeId in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24379, 21), 800}, // 920 MaxNodeRecursionAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24424, 21), 803}, // 921 MaxNumWorkgroupsAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25190, 16), 832}, // 922 MaxWorkDimINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25168, 22), 831}, // 923 MaxWorkgroupSizeINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25276, 24), 836}, // 924 MaximallyReconvergesKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25412, 22), 842}, // 925 MaximumRegistersINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25434, 24), 843}, // 926 MaximumRegistersIdINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25389, 23), 841}, // 927 NamedBarrierCountINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25509, 27), 844}, // 928 NamedMaximumRegistersINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25206, 20), 833}, // 929 NoGlobalOffsetINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24049, 34), 782}, // 930 NonCoherentColorAttachmentReadEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24083, 34), 783}, // 931 NonCoherentDepthAttachmentReadEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24117, 36), 784}, // 932 NonCoherentStencilAttachmentReadEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24201, 34), 792}, // 933 NonCoherentTileAttachmentReadQCOM in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25226, 22), 834}, // 934 NumSIMDWorkitemsINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25318, 21), 838}, // 935 OpacityMicromapIdKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23644, 16), 752}, // 936 OriginLowerLeft in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23628, 16), 751}, // 937 OriginUpperLeft in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23890, 16), 771}, // 938 OutputLineStrip in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24675, 15), 814}, // 939 OutputLinesEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24690, 14), 814}, // 940 OutputLinesNV in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23877, 13), 770}, // 941 OutputPoints in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24704, 20), 815}, // 942 OutputPrimitivesEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24724, 19), 815}, // 943 OutputPrimitivesNV in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23906, 20), 772}, // 944 OutputTriangleStrip in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24839, 19), 818}, // 945 OutputTrianglesEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24858, 18), 818}, // 946 OutputTrianglesNV in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23862, 15), 769}, // 947 OutputVertices in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23609, 19), 750}, // 948 PixelCenterInteger in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24876, 25), 819}, // 949 PixelInterlockOrderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24901, 27), 820}, // 950 PixelInterlockUnorderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23679, 10), 754}, // 951 PointMode in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24183, 18), 786}, // 952 PostDepthCoverage in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24596, 19), 810}, // 953 QuadDerivativesKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23847, 6), 767}, // 954 Quads in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25363, 26), 840}, // 955 RegisterMapInterfaceINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24615, 20), 811}, // 956 RequireFullQuadsKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(11625, 16), 790}, // 957 RoundingModeRTE in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25094, 21), 828}, // 958 RoundingModeRTNINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25073, 21), 827}, // 959 RoundingModeRTPINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(11641, 16), 791}, // 960 RoundingModeRTZ in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24928, 26), 821}, // 961 SampleInterlockOrderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24954, 28), 822}, // 962 SampleInterlockUnorderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25248, 28), 835}, // 963 SchedulerTargetFmaxMhzINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(14138, 23), 825}, // 964 Shader64BitIndexingEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(7999, 16), 802}, // 965 ShaderIndexAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24982, 31), 823}, // 966 ShadingRateInterlockOrderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25013, 33), 824}, // 967 ShadingRateInterlockUnorderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25046, 27), 826}, // 968 SharedLocalMemorySizeINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24635, 20), 812}, // 969 SharesInputWithAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(11600, 25), 789}, // 970 SignedZeroInfNanPreserve in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23524, 13), 745}, // 971 SpacingEqual in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23537, 22), 746}, // 972 SpacingFractionalEven in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23559, 21), 747}, // 973 SpacingFractionalOdd in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24400, 24), 801}, // 974 StaticNumWorkgroupsAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24549, 25), 808}, // 975 StencilRefGreaterBackAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24473, 26), 805}, // 976 StencilRefGreaterFrontAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24574, 22), 809}, // 977 StencilRefLessBackAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24499, 23), 806}, // 978 StencilRefLessFrontAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24326, 23), 797}, // 979 StencilRefReplacingEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24522, 27), 807}, // 980 StencilRefUnchangedBackAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24445, 28), 804}, // 981 StencilRefUnchangedFrontAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25339, 24), 839}, // 982 StreamingInterfaceINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(7106, 13), 777}, // 983 SubgroupSize in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24276, 21), 795}, // 984 SubgroupSizeFullQCOM in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24255, 21), 794}, // 985 SubgroupSizeHalfQCOM in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24153, 30), 785}, // 986 SubgroupUniformControlFlowKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23975, 22), 778}, // 987 SubgroupsPerWorkgroup in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23997, 24), 779}, // 988 SubgroupsPerWorkgroupId in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24235, 20), 793}, // 989 TileShadingRateQCOM in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23813, 10), 765}, // 990 Triangles in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23926, 12), 773}, // 991 VecTypeHint in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23594, 15), 749}, // 992 VertexOrderCcw in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23580, 14), 748}, // 993 VertexOrderCw in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23689, 4), 755}, // 994 Xfb in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(25674, 10), 856}, // 995 AnyHitKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25684, 9), 856}, // 996 AnyHitNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25735, 12), 859}, // 997 CallableKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25747, 11), 859}, // 998 CallableNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25693, 14), 857}, // 999 ClosestHitKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25707, 13), 857}, // 1000 ClosestHitNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(18306, 9), 849}, // 1001 Fragment in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25586, 10), 850}, // 1002 GLCompute in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(6587, 9), 848}, // 1003 Geometry in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25643, 16), 855}, // 1004 IntersectionKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25659, 15), 855}, // 1005 IntersectionNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(6278, 7), 851}, // 1006 Kernel in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25766, 8), 861}, // 1007 MeshEXT in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25603, 7), 853}, // 1008 MeshNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25720, 8), 858}, // 1009 MissKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25728, 7), 858}, // 1010 MissNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25610, 17), 854}, // 1011 RayGenerationKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25627, 16), 854}, // 1012 RayGenerationNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25758, 8), 860}, // 1013 TaskEXT in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25596, 7), 852}, // 1014 TaskNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25543, 20), 846}, // 1015 TessellationControl in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25563, 23), 847}, // 1016 TessellationEvaluation in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25536, 7), 845}, // 1017 Vertex in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25783, 12), 863}, // 1018 FlushToZero in SPV_OPERAND_TYPE_FPDENORM_MODE
  {IR(25774, 9), 862}, // 1019 Preserve in SPV_OPERAND_TYPE_FPDENORM_MODE
  {IR(25795, 12), 864}, // 1020 BFloat16KHR in SPV_OPERAND_TYPE_FPENCODING
  {IR(25863, 14), 869}, // 1021 Float4E2M1EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(25835, 14), 867}, // 1022 Float6E2M3EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(25849, 14), 868}, // 1023 Float6E3M2EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(25807, 14), 865}, // 1024 Float8E4M3EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(25821, 14), 866}, // 1025 Float8E5M2EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(11062, 22), 870}, // 1026 Float8UnsignedE8M0EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(11084, 10), 871}, // 1027 MXInt8EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(25882, 4), 873}, // 1028 ALT in SPV_OPERAND_TYPE_FPOPERATION_MODE
  {IR(25877, 5), 872}, // 1029 IEEE in SPV_OPERAND_TYPE_FPOPERATION_MODE
  {IR(25920, 14), 880}, // 1030 AllowContract in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25934, 23), 880}, // 1031 AllowContractFastINTEL in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25957, 13), 881}, // 1032 AllowReassoc in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25970, 18), 881}, // 1033 AllowReassocINTEL in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25904, 11), 878}, // 1034 AllowRecip in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25988, 15), 882}, // 1035 AllowTransform in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25915, 5), 879}, // 1036 Fast in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25900, 4), 877}, // 1037 NSZ in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(17902, 5), 874}, // 1038 None in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25893, 7), 876}, // 1039 NotInf in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25886, 7), 875}, // 1040 NotNaN in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(26003, 4), 883}, // 1041 RTE in SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {IR(26015, 4), 886}, // 1042 RTN in SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {IR(26011, 4), 885}, // 1043 RTP in SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {IR(26007, 4), 884}, // 1044 RTZ in SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {IR(26051, 18), 889}, // 1045 Horizontal2Pixels in SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {IR(26069, 18), 890}, // 1046 Horizontal4Pixels in SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {IR(26019, 16), 887}, // 1047 Vertical2Pixels in SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {IR(26035, 16), 888}, // 1048 Vertical4Pixels in SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {IR(26110, 6), 895}, // 1049 Const in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(26094, 11), 893}, // 1050 DontInline in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(26087, 7), 892}, // 1051 Inline in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(17902, 5), 891}, // 1052 None in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(16397, 11), 896}, // 1053 OptNoneEXT in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(16408, 13), 896}, // 1054 OptNoneINTEL in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(26105, 5), 894}, // 1055 Pure in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(26126, 6), 899}, // 1056 ByVal in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(26137, 8), 901}, // 1057 NoAlias in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(26145, 10), 902}, // 1058 NoCapture in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(26163, 12), 904}, // 1059 NoReadWrite in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(26155, 8), 903}, // 1060 NoWrite in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(26175, 21), 905}, // 1061 RuntimeAlignedALTERA in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(26196, 20), 905}, // 1062 RuntimeAlignedINTEL in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(26121, 5), 898}, // 1063 Sext in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(26132, 5), 900}, // 1064 Sret in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(26116, 5), 897}, // 1065 Zext in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(26216, 14), 906}, // 1066 Gather4x1QCOM in SPV_OPERAND_TYPE_GATHER_MODES
  {IR(26230, 12), 907}, // 1067 GatherDQCOM in SPV_OPERAND_TYPE_GATHER_MODES
  {IR(26242, 13), 908}, // 1068 GatherH2QCOM in SPV_OPERAND_TYPE_GATHER_MODES
  {IR(26255, 13), 909}, // 1069 GatherV2QCOM in SPV_OPERAND_TYPE_GATHER_MODES
  {IR(26303, 16), 913}, // 1070 ClusteredReduce in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(26289, 14), 912}, // 1071 ExclusiveScan in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(26275, 14), 911}, // 1072 InclusiveScan in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(26415, 28), 916}, // 1073 PartitionedExclusiveScanEXT in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(26443, 27), 916}, // 1074 PartitionedExclusiveScanNV in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(26360, 28), 915}, // 1075 PartitionedInclusiveScanEXT in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(26388, 27), 915}, // 1076 PartitionedInclusiveScanNV in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(26319, 21), 914}, // 1077 PartitionedReduceEXT in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(26340, 20), 914}, // 1078 PartitionedReduceNV in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(26268, 7), 910}, // 1079 Reduce in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(26470, 10), 917}, // 1080 NoneINTEL in SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {IR(26480, 10), 918}, // 1081 ReadINTEL in SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {IR(26501, 15), 920}, // 1082 ReadWriteINTEL in SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {IR(26490, 11), 919}, // 1083 WriteINTEL in SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {IR(26516, 5), 922}, // 1084 Bias in SPV_OPERAND_TYPE_IMAGE
  {IR(26530, 12), 925}, // 1085 ConstOffset in SPV_OPERAND_TYPE_IMAGE
  {IR(26542, 13), 927}, // 1086 ConstOffsets in SPV_OPERAND_TYPE_IMAGE
  {IR(26525, 5), 924}, // 1087 Grad in SPV_OPERAND_TYPE_IMAGE
  {IR(26521, 4), 923}, // 1088 Lod in SPV_OPERAND_TYPE_IMAGE
  {IR(26555, 19), 930}, // 1089 MakeTexelAvailable in SPV_OPERAND_TYPE_IMAGE
  {IR(26574, 22), 930}, // 1090 MakeTexelAvailableKHR in SPV_OPERAND_TYPE_IMAGE
  {IR(26596, 17), 931}, // 1091 MakeTexelVisible in SPV_OPERAND_TYPE_IMAGE
  {IR(26613, 20), 931}, // 1092 MakeTexelVisibleKHR in SPV_OPERAND_TYPE_IMAGE
  {IR(10330, 7), 929}, // 1093 MinLod in SPV_OPERAND_TYPE_IMAGE
  {IR(26633, 16), 932}, // 1094 NonPrivateTexel in SPV_OPERAND_TYPE_IMAGE
  {IR(26649, 19), 932}, // 1095 NonPrivateTexelKHR in SPV_OPERAND_TYPE_IMAGE
  {IR(17902, 5), 921}, // 1096 None in SPV_OPERAND_TYPE_IMAGE
  {IR(26721, 12), 936}, // 1097 Nontemporal in SPV_OPERAND_TYPE_IMAGE
  {IR(19604, 7), 926}, // 1098 Offset in SPV_OPERAND_TYPE_IMAGE
  {IR(26733, 8), 937}, // 1099 Offsets in SPV_OPERAND_TYPE_IMAGE
  {IR(19401, 7), 928}, // 1100 Sample in SPV_OPERAND_TYPE_IMAGE
  {IR(26699, 11), 934}, // 1101 SignExtend in SPV_OPERAND_TYPE_IMAGE
  {IR(26668, 14), 933}, // 1102 VolatileTexel in SPV_OPERAND_TYPE_IMAGE
  {IR(26682, 17), 933}, // 1103 VolatileTexelKHR in SPV_OPERAND_TYPE_IMAGE
  {IR(26710, 11), 935}, // 1104 ZeroExtend in SPV_OPERAND_TYPE_IMAGE
  {IR(17799, 6), 952}, // 1105 Float in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26902, 10), 951}, // 1106 HalfFloat in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26837, 12), 946}, // 1107 SignedInt16 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26849, 12), 947}, // 1108 SignedInt32 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26826, 11), 945}, // 1109 SignedInt8 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26751, 11), 939}, // 1110 SnormInt16 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26741, 10), 938}, // 1111 SnormInt8 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26811, 15), 944}, // 1112 UnormInt101010 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26923, 17), 954}, // 1113 UnormInt101010_2 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26940, 16), 955}, // 1114 UnormInt10X6EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(27073, 16), 962}, // 1115 UnormInt12X4EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(27089, 16), 963}, // 1116 UnormInt14X2EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26772, 11), 941}, // 1117 UnormInt16 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26912, 11), 953}, // 1118 UnormInt24 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26996, 20), 958}, // 1119 UnormInt2_101010EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26762, 10), 940}, // 1120 UnormInt8 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26797, 14), 943}, // 1121 UnormShort555 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26783, 14), 942}, // 1122 UnormShort565 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(27016, 19), 959}, // 1123 UnsignedInt10X6EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(27035, 19), 960}, // 1124 UnsignedInt12X4EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(27054, 19), 961}, // 1125 UnsignedInt14X2EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26874, 14), 949}, // 1126 UnsignedInt16 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26888, 14), 950}, // 1127 UnsignedInt32 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26861, 13), 948}, // 1128 UnsignedInt8 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26956, 20), 956}, // 1129 UnsignedIntRaw10EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26976, 20), 957}, // 1130 UnsignedIntRaw12EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(27107, 2), 965}, // 1131 A in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27208, 5), 983}, // 1132 ABGR in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27129, 5), 971}, // 1133 ARGB in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27124, 5), 970}, // 1134 BGRA in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27166, 6), 977}, // 1135 Depth in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27172, 13), 978}, // 1136 DepthStencil in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27134, 10), 972}, // 1137 Intensity in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27144, 10), 973}, // 1138 Luminance in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27105, 2), 964}, // 1139 R in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27112, 3), 967}, // 1140 RA in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27109, 3), 966}, // 1141 RG in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27115, 4), 968}, // 1142 RGB in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27119, 5), 969}, // 1143 RGBA in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27161, 5), 976}, // 1144 RGBx in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27157, 4), 975}, // 1145 RGx in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27154, 3), 974}, // 1146 Rx in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27202, 6), 982}, // 1147 sBGRA in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27185, 5), 979}, // 1148 sRGB in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27196, 6), 981}, // 1149 sRGBA in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27190, 6), 980}, // 1150 sRGBx in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(27213, 28), 984}, // 1151 InitOnDeviceReprogramALTERA in SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {IR(27241, 27), 984}, // 1152 InitOnDeviceReprogramINTEL in SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {IR(27268, 24), 985}, // 1153 InitOnDeviceResetALTERA in SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {IR(27292, 23), 985}, // 1154 InitOnDeviceResetINTEL in SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {IR(27315, 7), 986}, // 1155 NoWait in SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {IR(27322, 11), 987}, // 1156 WaitKernel in SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {IR(27333, 14), 988}, // 1157 WaitWorkGroup in SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {IR(27347, 12), 990}, // 1158 CmdExecTime in SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO
  {IR(17902, 5), 989}, // 1159 None in SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO
  {IR(27359, 13), 992}, // 1160 MayUsePrintf in SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS
  {IR(17902, 5), 991}, // 1161 None in SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS
  {IR(27372, 7), 993}, // 1162 Export in SPV_OPERAND_TYPE_LINKAGE_TYPE
  {IR(27379, 7), 994}, // 1163 Import in SPV_OPERAND_TYPE_LINKAGE_TYPE
  {IR(27386, 12), 995}, // 1164 LinkOnceODR in SPV_OPERAND_TYPE_LINKAGE_TYPE
  {IR(27398, 8), 996}, // 1165 WeakAMD in SPV_OPERAND_TYPE_LINKAGE_TYPE
  {IR(27420, 12), 998}, // 1166 CachedINTEL in SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {IR(27472, 17), 1001}, // 1167 ConstCachedINTEL in SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {IR(27447, 25), 1000}, // 1168 InvalidateAfterReadINTEL in SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {IR(27432, 15), 999}, // 1169 StreamingINTEL in SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {IR(27406, 14), 997}, // 1170 UncachedINTEL in SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {IR(27612, 22), 1014}, // 1171 DependencyArrayALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27634, 21), 1014}, // 1172 DependencyArrayINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27507, 19), 1005}, // 1173 DependencyInfinite in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27526, 17), 1006}, // 1174 DependencyLength in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27496, 11), 1004}, // 1175 DontUnroll in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(21997, 25), 1012}, // 1176 InitiationIntervalALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(22022, 24), 1012}, // 1177 InitiationIntervalINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27571, 18), 1009}, // 1178 IterationMultiple in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27655, 19), 1016}, // 1179 LoopCoalesceALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27674, 18), 1016}, // 1180 LoopCoalesceINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27817, 16), 1020}, // 1181 LoopCountALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27833, 15), 1020}, // 1182 LoopCountINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(22046, 21), 1013}, // 1183 MaxConcurrencyALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(22067, 20), 1013}, // 1184 MaxConcurrencyINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27692, 22), 1017}, // 1185 MaxInterleavingALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27714, 21), 1017}, // 1186 MaxInterleavingINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27557, 14), 1008}, // 1187 MaxIterations in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27848, 27), 1021}, // 1188 MaxReinvocationDelayALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27875, 26), 1021}, // 1189 MaxReinvocationDelayINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27543, 14), 1007}, // 1190 MinIterations in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(11929, 23), 1022}, // 1191 MultipleWaitQueuesQCOM in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27788, 15), 1019}, // 1192 NoFusionALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27803, 14), 1019}, // 1193 NoFusionINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(17902, 5), 1002}, // 1194 None in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27599, 13), 1011}, // 1195 PartialCount in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27589, 10), 1010}, // 1196 PeelCount in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(22087, 21), 1015}, // 1197 PipelineEnableALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(22108, 20), 1015}, // 1198 PipelineEnableINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27735, 27), 1018}, // 1199 SpeculatedIterationsALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27762, 26), 1018}, // 1200 SpeculatedIterationsINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27489, 7), 1003}, // 1201 Unroll in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(28184, 27), 1036}, // 1202 MatrixAPackedBFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28132, 26), 1034}, // 1203 MatrixAPackedFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28354, 29), 1042}, // 1204 MatrixAPackedFloat4E2M1INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28238, 29), 1038}, // 1205 MatrixAPackedFloat8E4M3INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28296, 29), 1040}, // 1206 MatrixAPackedFloat8E5M2INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28052, 23), 1030}, // 1207 MatrixAPackedInt4INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28006, 23), 1028}, // 1208 MatrixAPackedInt8INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27901, 29), 1024}, // 1209 MatrixASignedComponentsINTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28098, 17), 1032}, // 1210 MatrixATF32INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28211, 27), 1037}, // 1211 MatrixBPackedBFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28158, 26), 1035}, // 1212 MatrixBPackedFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28383, 29), 1043}, // 1213 MatrixBPackedFloat4E2M1INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28267, 29), 1039}, // 1214 MatrixBPackedFloat8E4M3INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28325, 29), 1041}, // 1215 MatrixBPackedFloat8E5M2INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28075, 23), 1031}, // 1216 MatrixBPackedInt4INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28029, 23), 1029}, // 1217 MatrixBPackedInt8INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27930, 29), 1025}, // 1218 MatrixBSignedComponentsINTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28115, 17), 1033}, // 1219 MatrixBTF32INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27959, 21), 1026}, // 1220 MatrixCBFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27980, 26), 1027}, // 1221 MatrixResultBFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(17902, 5), 1023}, // 1222 None in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(28545, 20), 1051}, // 1223 AliasScopeINTELMask in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(28412, 8), 1046}, // 1224 Aligned in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(28420, 21), 1048}, // 1225 MakePointerAvailable in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(28441, 24), 1048}, // 1226 MakePointerAvailableKHR in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(28465, 19), 1049}, // 1227 MakePointerVisible in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(28484, 22), 1049}, // 1228 MakePointerVisibleKHR in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(28565, 17), 1052}, // 1229 NoAliasINTELMask in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(28506, 18), 1050}, // 1230 NonPrivatePointer in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(28524, 21), 1050}, // 1231 NonPrivatePointerKHR in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(17902, 5), 1044}, // 1232 None in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(26721, 12), 1047}, // 1233 Nontemporal in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(19435, 9), 1045}, // 1234 Volatile in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(28589, 8), 1054}, // 1235 GLSL450 in SPV_OPERAND_TYPE_MEMORY_MODEL
  {IR(28597, 7), 1055}, // 1236 OpenCL in SPV_OPERAND_TYPE_MEMORY_MODEL
  {IR(28582, 7), 1053}, // 1237 Simple in SPV_OPERAND_TYPE_MEMORY_MODEL
  {IR(28604, 7), 1056}, // 1238 Vulkan in SPV_OPERAND_TYPE_MEMORY_MODEL
  {IR(28611, 10), 1056}, // 1239 VulkanKHR in SPV_OPERAND_TYPE_MEMORY_MODEL
  {IR(28629, 8), 1058}, // 1240 Acquire in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28645, 15), 1060}, // 1241 AcquireRelease in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28749, 20), 1066}, // 1242 AtomicCounterMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28728, 21), 1065}, // 1243 CrossWorkgroupMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28769, 12), 1067}, // 1244 ImageMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28810, 14), 1069}, // 1245 MakeAvailable in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28824, 17), 1069}, // 1246 MakeAvailableKHR in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28841, 12), 1070}, // 1247 MakeVisible in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28853, 15), 1070}, // 1248 MakeVisibleKHR in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(17902, 5), 1057}, // 1249 None in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28781, 13), 1068}, // 1250 OutputMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28794, 16), 1068}, // 1251 OutputMemoryKHR in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28621, 8), 1057}, // 1252 Relaxed in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28637, 8), 1059}, // 1253 Release in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28660, 23), 1061}, // 1254 SequentiallyConsistent in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28697, 15), 1063}, // 1255 SubgroupMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28683, 14), 1062}, // 1256 UniformMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(19435, 9), 1071}, // 1257 Volatile in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28712, 16), 1064}, // 1258 WorkgroupMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28868, 10), 1072}, // 1259 AutoINTEL in SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS
  {IR(28883, 4), 1074}, // 1260 SAT in SPV_OPERAND_TYPE_OVERFLOW_MODES
  {IR(28896, 8), 1076}, // 1261 SAT_SYM in SPV_OPERAND_TYPE_OVERFLOW_MODES
  {IR(28887, 9), 1075}, // 1262 SAT_ZERO in SPV_OPERAND_TYPE_OVERFLOW_MODES
  {IR(28878, 5), 1073}, // 1263 WRAP in SPV_OPERAND_TYPE_OVERFLOW_MODES
  {IR(28904, 25), 1077}, // 1264 PackedVectorFormat4x8Bit in SPV_OPERAND_TYPE_PACKED_VECTOR_FORMAT
  {IR(28929, 28), 1077}, // 1265 PackedVectorFormat4x8BitKHR in SPV_OPERAND_TYPE_PACKED_VECTOR_FORMAT
  {IR(28970, 4), 1080}, // 1266 RND in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(29003, 9), 1084}, // 1267 RND_CONV in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(29012, 13), 1085}, // 1268 RND_CONV_ODD in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28983, 8), 1082}, // 1269 RND_INF in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28991, 12), 1083}, // 1270 RND_MIN_INF in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28974, 9), 1081}, // 1271 RND_ZERO in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28957, 4), 1078}, // 1272 TRN in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28961, 9), 1079}, // 1273 TRN_ZERO in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(17902, 5), 1086}, // 1274 None in SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {IR(29025, 25), 1087}, // 1275 RobustnessPerComponentNV in SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {IR(29050, 23), 1088}, // 1276 RobustnessPerElementNV in SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {IR(29142, 27), 1094}, // 1277 CullBackFacingTrianglesKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29169, 28), 1095}, // 1278 CullFrontFacingTrianglesKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29211, 16), 1097}, // 1279 CullNoOpaqueKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29197, 14), 1096}, // 1280 CullOpaqueKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29311, 30), 1100}, // 1281 ForceOpacityMicromap2StateEXT in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29281, 30), 1100}, // 1282 ForceOpacityMicromap2StateKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29083, 12), 1091}, // 1283 NoOpaqueKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(18881, 8), 1089}, // 1284 NoneKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29073, 10), 1090}, // 1285 OpaqueKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29268, 13), 1099}, // 1286 SkipAABBsKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29244, 24), 1098}, // 1287 SkipBuiltinPrimitivesNV in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29118, 24), 1093}, // 1288 SkipClosestHitShaderKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29227, 17), 1098}, // 1289 SkipTrianglesKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29095, 23), 1092}, // 1290 TerminateOnFirstHitKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(29382, 37), 1102}, // 1291 RayQueryCandidateIntersectionAABBKHR in SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE
  {IR(29341, 41), 1101}, // 1292 RayQueryCandidateIntersectionTriangleKHR in SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE
  {IR(29497, 42), 1105}, // 1293 RayQueryCommittedIntersectionGeneratedKHR in SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {IR(29419, 37), 1103}, // 1294 RayQueryCommittedIntersectionNoneKHR in SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {IR(29456, 41), 1104}, // 1295 RayQueryCommittedIntersectionTriangleKHR in SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {IR(29539, 33), 1106}, // 1296 RayQueryCandidateIntersectionKHR in SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION
  {IR(29572, 33), 1107}, // 1297 RayQueryCommittedIntersectionKHR in SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION
  {IR(29617, 6), 1110}, // 1298 Clamp in SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {IR(29605, 12), 1109}, // 1299 ClampToEdge in SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {IR(17902, 5), 1108}, // 1300 None in SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {IR(29623, 7), 1111}, // 1301 Repeat in SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {IR(29630, 15), 1112}, // 1302 RepeatMirrored in SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {IR(29653, 7), 1114}, // 1303 Linear in SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE
  {IR(29645, 8), 1113}, // 1304 Nearest in SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE
  {IR(30335, 21), 1181}, // 1305 CompressedNV124RQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30378, 23), 1183}, // 1306 CompressedNV124RUVQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30356, 22), 1182}, // 1307 CompressedNV124RYQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30155, 19), 1172}, // 1308 CompressedNV12QCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30194, 21), 1174}, // 1309 CompressedNV12UVQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30174, 20), 1173}, // 1310 CompressedNV12YQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30215, 19), 1175}, // 1311 CompressedP010QCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30254, 21), 1177}, // 1312 CompressedP010UVQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30234, 20), 1176}, // 1313 CompressedP010YQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30117, 19), 1170}, // 1314 CompressedRGBAQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30136, 19), 1171}, // 1315 CompressedRGBxQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30275, 19), 1178}, // 1316 CompressedTP10QCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30314, 21), 1180}, // 1317 CompressedTP10UVQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30294, 20), 1179}, // 1318 CompressedTP10YQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29953, 9), 1157}, // 1319 NV12QCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29972, 11), 1159}, // 1320 NV12UVQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29962, 10), 1158}, // 1321 NV12YQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29983, 9), 1160}, // 1322 P010QCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30002, 11), 1162}, // 1323 P010UVQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29992, 10), 1161}, // 1324 P010YQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29718, 13), 1123}, // 1325 R11fG11fB10f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29760, 4), 1129}, // 1326 R16 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29798, 9), 1134}, // 1327 R16Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29731, 5), 1124}, // 1328 R16f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29860, 5), 1143}, // 1329 R16i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29931, 6), 1153}, // 1330 R16ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29684, 5), 1118}, // 1331 R32f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29838, 5), 1139}, // 1332 R32i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29895, 6), 1148}, // 1333 R32ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29948, 5), 1156}, // 1334 R64i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29942, 6), 1155}, // 1335 R64ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29764, 3), 1130}, // 1336 R8 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29807, 8), 1135}, // 1337 R8Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29865, 4), 1144}, // 1338 R8i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29937, 5), 1154}, // 1339 R8ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29751, 5), 1127}, // 1340 Rg16 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29779, 10), 1132}, // 1341 Rg16Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29712, 6), 1122}, // 1342 Rg16f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29849, 6), 1141}, // 1343 Rg16i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29918, 7), 1151}, // 1344 Rg16ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29706, 6), 1121}, // 1345 Rg32f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29843, 6), 1140}, // 1346 Rg32i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29911, 7), 1150}, // 1347 Rg32ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29756, 4), 1128}, // 1348 Rg8 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29789, 9), 1133}, // 1349 Rg8Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29855, 5), 1142}, // 1350 Rg8i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29925, 6), 1152}, // 1351 Rg8ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29743, 8), 1126}, // 1352 Rgb10A2 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29901, 10), 1149}, // 1353 Rgb10a2ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29736, 7), 1125}, // 1354 Rgba16 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29767, 12), 1131}, // 1355 Rgba16Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29676, 8), 1117}, // 1356 Rgba16f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29823, 8), 1137}, // 1357 Rgba16i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29878, 9), 1146}, // 1358 Rgba16ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29668, 8), 1116}, // 1359 Rgba32f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29815, 8), 1136}, // 1360 Rgba32i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29869, 9), 1145}, // 1361 Rgba32ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29689, 6), 1119}, // 1362 Rgba8 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29695, 11), 1120}, // 1363 Rgba8Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29831, 7), 1138}, // 1364 Rgba8i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29887, 8), 1147}, // 1365 Rgba8ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30013, 9), 1163}, // 1366 TP10QCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30032, 11), 1165}, // 1367 TP10UVQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30022, 10), 1164}, // 1368 TP10YQCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30043, 17), 1166}, // 1369 UNORM_MIPI10QCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30060, 17), 1167}, // 1370 UNORM_MIPI12QCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30077, 20), 1168}, // 1371 UNSIGNED_MIPI10QCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30097, 20), 1169}, // 1372 UNSIGNED_MIPI12QCOM in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29660, 8), 1115}, // 1373 Unknown in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(30401, 12), 1184}, // 1374 CrossDevice in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(30413, 7), 1185}, // 1375 Device in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(30439, 11), 1188}, // 1376 Invocation in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(30450, 12), 1189}, // 1377 QueueFamily in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(30462, 15), 1189}, // 1378 QueueFamilyKHR in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(30477, 14), 1190}, // 1379 ShaderCallKHR in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(30430, 9), 1187}, // 1380 Subgroup in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(30420, 10), 1186}, // 1381 Workgroup in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(30499, 12), 1193}, // 1382 DontFlatten in SPV_OPERAND_TYPE_SELECTION_CONTROL
  {IR(30491, 8), 1192}, // 1383 Flatten in SPV_OPERAND_TYPE_SELECTION_CONTROL
  {IR(17902, 5), 1191}, // 1384 None in SPV_OPERAND_TYPE_SELECTION_CONTROL
  {IR(30511, 29), 1194}, // 1385 IdentifierPossibleDuplicates in SPV_OPERAND_TYPE_SHDEBUG100_BUILD_IDENTIFIER_FLAGS
  {IR(17783, 8), 1196}, // 1386 Address in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17791, 8), 1197}, // 1387 Boolean in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17799, 6), 1198}, // 1388 Float in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17805, 7), 1199}, // 1389 Signed in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17812, 11), 1200}, // 1390 SignedChar in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17823, 9), 1201}, // 1391 Unsigned in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17832, 13), 1202}, // 1392 UnsignedChar in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17771, 12), 1195}, // 1393 Unspecified in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17845, 6), 1203}, // 1394 Class in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17851, 10), 1204}, // 1395 Structure in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17861, 6), 1205}, // 1396 Union in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17882, 20), 1207}, // 1397 ImportedDeclaration in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY
  {IR(17867, 15), 1206}, // 1398 ImportedModule in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY
  {IR(17991, 15), 1215}, // 1399 FlagArtificial in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18006, 13), 1216}, // 1400 FlagExplicit in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17979, 12), 1214}, // 1401 FlagFwdDecl in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18069, 21), 1220}, // 1402 FlagIndirectVariable in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17962, 17), 1213}, // 1403 FlagIsDefinition in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18146, 16), 1224}, // 1404 FlagIsEnumClass in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17950, 12), 1212}, // 1405 FlagIsLocal in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18130, 16), 1223}, // 1406 FlagIsOptimized in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17923, 14), 1210}, // 1407 FlagIsPrivate in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17907, 16), 1209}, // 1408 FlagIsProtected in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17937, 13), 1211}, // 1409 FlagIsPublic in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18090, 20), 1221}, // 1410 FlagLValueReference in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18034, 18), 1218}, // 1411 FlagObjectPointer in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18019, 15), 1217}, // 1412 FlagPrototyped in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18110, 20), 1222}, // 1413 FlagRValueReference in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18052, 17), 1219}, // 1414 FlagStaticMember in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18182, 24), 1226}, // 1415 FlagTypePassByReference in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18162, 20), 1225}, // 1416 FlagTypePassByValue in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(30540, 26), 1227}, // 1417 FlagUnknownPhysicalLayout in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17902, 5), 1208}, // 1418 None in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(18267, 9), 1232}, // 1419 BitPiece in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(18299, 7), 1236}, // 1420 Constu in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(18206, 6), 1228}, // 1421 Deref in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(18306, 9), 1237}, // 1422 Fragment in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(18217, 6), 1230}, // 1423 Minus in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(18212, 5), 1229}, // 1424 Plus in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(18256, 11), 1231}, // 1425 PlusUconst in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(18288, 11), 1235}, // 1426 StackValue in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(18276, 5), 1233}, // 1427 Swap in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(18281, 7), 1234}, // 1428 Xderef in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(18351, 11), 1241}, // 1429 AtomicType in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(18315, 10), 1238}, // 1430 ConstType in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(18338, 13), 1240}, // 1431 RestrictType in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(18325, 13), 1239}, // 1432 VolatileType in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(30658, 9), 1257}, // 1433 ApilaJai in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30601, 15), 1248}, // 1434 CPP_for_OpenCL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30566, 5), 1243}, // 1435 ESSL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30571, 5), 1244}, // 1436 GLSL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30621, 7), 1250}, // 1437 HERO_C in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30596, 5), 1247}, // 1438 HLSL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30628, 5), 1251}, // 1439 NZSL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30576, 9), 1245}, // 1440 OpenCL_C in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30585, 11), 1246}, // 1441 OpenCL_CPP in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30653, 5), 1256}, // 1442 Pred in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30648, 5), 1255}, // 1443 Rust in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30616, 5), 1249}, // 1444 SYCL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30638, 6), 1253}, // 1445 Slang in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29660, 8), 1242}, // 1446 Unknown in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30633, 5), 1252}, // 1447 WGSL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30644, 4), 1254}, // 1448 Zig in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(30749, 14), 1268}, // 1449 AtomicCounter in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30831, 16), 1274}, // 1450 CallableDataKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30847, 15), 1274}, // 1451 CallableDataNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31167, 17), 1284}, // 1452 CodeSectionINTEL in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30696, 15), 1263}, // 1453 CrossWorkgroup in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31184, 17), 1285}, // 1454 DeviceOnlyALTERA in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31201, 16), 1285}, // 1455 DeviceOnlyINTEL in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30719, 9), 1265}, // 1456 Function in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30728, 8), 1266}, // 1457 Generic in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30936, 16), 1277}, // 1458 HitAttributeKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30952, 15), 1277}, // 1459 HitAttributeNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31145, 22), 1283}, // 1460 HitObjectAttributeEXT in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31100, 21), 1281}, // 1461 HitObjectAttributeNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31217, 15), 1286}, // 1462 HostOnlyALTERA in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31232, 14), 1286}, // 1463 HostOnlyINTEL in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30763, 6), 1269}, // 1464 Image in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30862, 24), 1275}, // 1465 IncomingCallableDataKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30886, 23), 1275}, // 1466 IncomingCallableDataNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30967, 22), 1278}, // 1467 IncomingRayPayloadKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30989, 21), 1278}, // 1468 IncomingRayPayloadNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30683, 6), 1259}, // 1469 Input in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30815, 16), 1273}, // 1470 NodePayloadAMDX in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30689, 7), 1261}, // 1471 Output in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31053, 22), 1280}, // 1472 PhysicalStorageBuffer in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31075, 25), 1280}, // 1473 PhysicalStorageBufferEXT in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30711, 8), 1264}, // 1474 Private in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30736, 13), 1267}, // 1475 PushConstant in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30909, 14), 1276}, // 1476 RayPayloadKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30923, 13), 1276}, // 1477 RayPayloadNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31010, 22), 1279}, // 1478 ShaderRecordBufferKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31032, 21), 1279}, // 1479 ShaderRecordBufferNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30769, 14), 1270}, // 1480 StorageBuffer in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(31121, 24), 1282}, // 1481 TaskPayloadWorkgroupEXT in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30796, 19), 1272}, // 1482 TileAttachmentQCOM in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30783, 13), 1271}, // 1483 TileImageEXT in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(19486, 8), 1260}, // 1484 Uniform in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30667, 16), 1258}, // 1485 UniformConstant in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(30420, 10), 1262}, // 1486 Workgroup in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(27432, 15), 1290}, // 1487 StreamingINTEL in SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {IR(27406, 14), 1287}, // 1488 UncachedINTEL in SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {IR(31264, 15), 1289}, // 1489 WriteBackINTEL in SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {IR(31246, 18), 1288}, // 1490 WriteThroughINTEL in SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {IR(31290, 11), 1293}, // 1491 DecodeFunc in SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {IR(31301, 17), 1294}, // 1492 DecodeVectorFunc in SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {IR(17902, 5), 1291}, // 1493 None in SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {IR(31279, 11), 1292}, // 1494 TensorView in SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {IR(29605, 12), 1297}, // 1495 ClampToEdge in SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {IR(19444, 9), 1296}, // 1496 Constant in SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {IR(29623, 7), 1298}, // 1497 Repeat in SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {IR(29630, 15), 1299}, // 1498 RepeatMirrored in SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {IR(31318, 10), 1295}, // 1499 Undefined in SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {IR(31371, 24), 1303}, // 1500 MakeElementAvailableARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {IR(31395, 22), 1304}, // 1501 MakeElementVisibleARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {IR(31417, 21), 1305}, // 1502 NonPrivateElementARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {IR(31328, 8), 1300}, // 1503 NoneARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {IR(31336, 15), 1301}, // 1504 NontemporalARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {IR(31351, 20), 1302}, // 1505 OutOfBoundsValueARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
}};

IndexRange OperandNameRangeForKind(spv_operand_type_t type) {
  switch(type) {
    case SPV_OPERAND_TYPE_ACCESS_QUALIFIER: return IR(0, 3);
    case SPV_OPERAND_TYPE_ACCESS_SHAPE: return IR(3, 4);
    case SPV_OPERAND_TYPE_ADDRESSING_MODEL: return IR(7, 5);
    case SPV_OPERAND_TYPE_BUILT_IN: return IR(12, 153);
    case SPV_OPERAND_TYPE_CAPABILITY: return IR(165, 377);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(542, 8);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE: return IR(550, 3);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY: return IR(553, 2);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS: return IR(555, 19);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION: return IR(574, 10);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER: return IR(584, 4);
    case SPV_OPERAND_TYPE_COMPONENT_TYPE: return IR(588, 30);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT: return IR(618, 4);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS: return IR(622, 6);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE: return IR(628, 3);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE: return IR(631, 3);
    case SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT: return IR(634, 8);
    case SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(642, 8);
    case SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE: return IR(650, 3);
    case SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS: return IR(653, 16);
    case SPV_OPERAND_TYPE_DEBUG_OPERATION: return IR(669, 9);
    case SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER: return IR(678, 3);
    case SPV_OPERAND_TYPE_DECORATION: return IR(681, 200);
    case SPV_OPERAND_TYPE_DIMENSIONALITY: return IR(881, 8);
    case SPV_OPERAND_TYPE_EXECUTION_MODE: return IR(889, 106);
    case SPV_OPERAND_TYPE_EXECUTION_MODEL: return IR(995, 23);
    case SPV_OPERAND_TYPE_FPDENORM_MODE: return IR(1018, 2);
    case SPV_OPERAND_TYPE_FPENCODING: return IR(1020, 8);
    case SPV_OPERAND_TYPE_FPOPERATION_MODE: return IR(1028, 2);
    case SPV_OPERAND_TYPE_FP_FAST_MATH_MODE: return IR(1030, 11);
    case SPV_OPERAND_TYPE_FP_ROUNDING_MODE: return IR(1041, 4);
    case SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE: return IR(1045, 4);
    case SPV_OPERAND_TYPE_FUNCTION_CONTROL: return IR(1049, 7);
    case SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE: return IR(1056, 10);
    case SPV_OPERAND_TYPE_GATHER_MODES: return IR(1066, 4);
    case SPV_OPERAND_TYPE_GROUP_OPERATION: return IR(1070, 10);
    case SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER: return IR(1080, 4);
    case SPV_OPERAND_TYPE_IMAGE: return IR(1084, 21);
    case SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE: return IR(1105, 26);
    case SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER: return IR(1131, 20);
    case SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER: return IR(1151, 4);
    case SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS: return IR(1155, 3);
    case SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO: return IR(1158, 2);
    case SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS: return IR(1160, 2);
    case SPV_OPERAND_TYPE_LINKAGE_TYPE: return IR(1162, 4);
    case SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL: return IR(1166, 5);
    case SPV_OPERAND_TYPE_LOOP_CONTROL: return IR(1171, 31);
    case SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS: return IR(1202, 21);
    case SPV_OPERAND_TYPE_MEMORY_ACCESS: return IR(1223, 12);
    case SPV_OPERAND_TYPE_MEMORY_MODEL: return IR(1235, 5);
    case SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID: return IR(1240, 19);
    case SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS: return IR(1259, 1);
    case SPV_OPERAND_TYPE_OVERFLOW_MODES: return IR(1260, 4);
    case SPV_OPERAND_TYPE_PACKED_VECTOR_FORMAT: return IR(1264, 2);
    case SPV_OPERAND_TYPE_QUANTIZATION_MODES: return IR(1266, 8);
    case SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS: return IR(1274, 3);
    case SPV_OPERAND_TYPE_RAY_FLAGS: return IR(1277, 14);
    case SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE: return IR(1291, 2);
    case SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE: return IR(1293, 3);
    case SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION: return IR(1296, 2);
    case SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE: return IR(1298, 5);
    case SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE: return IR(1303, 2);
    case SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT: return IR(1305, 69);
    case SPV_OPERAND_TYPE_SCOPE_ID: return IR(1374, 8);
    case SPV_OPERAND_TYPE_SELECTION_CONTROL: return IR(1382, 3);
    case SPV_OPERAND_TYPE_SHDEBUG100_BUILD_IDENTIFIER_FLAGS: return IR(1385, 1);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(1386, 8);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE: return IR(1394, 3);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY: return IR(1397, 2);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS: return IR(1399, 20);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION: return IR(1419, 10);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER: return IR(1429, 4);
    case SPV_OPERAND_TYPE_SOURCE_LANGUAGE: return IR(1433, 16);
    case SPV_OPERAND_TYPE_STORAGE_CLASS: return IR(1449, 38);
    case SPV_OPERAND_TYPE_STORE_CACHE_CONTROL: return IR(1487, 4);
    case SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS: return IR(1491, 4);
    case SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE: return IR(1495, 5);
    case SPV_OPERAND_TYPE_TENSOR_OPERANDS: return IR(1500, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_IMAGE: return IR(1084, 21);
    case SPV_OPERAND_TYPE_OPTIONAL_ACCESS_QUALIFIER: return IR(0, 3);
    case SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS: return IR(1223, 12);
    case SPV_OPERAND_TYPE_OPTIONAL_PACKED_VECTOR_FORMAT: return IR(1264, 2);
    case SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS: return IR(622, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS: return IR(1202, 21);
    case SPV_OPERAND_TYPE_OPTIONAL_RAW_ACCESS_CHAIN_OPERANDS: return IR(1274, 3);
    case SPV_OPERAND_TYPE_OPTIONAL_FPENCODING: return IR(1020, 8);
    case SPV_OPERAND_TYPE_OPTIONAL_TENSOR_OPERANDS: return IR(1500, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_CAPABILITY: return IR(165, 377);
    default: break;
  }
  return IR(0,0);
}

// Instruction descriptions, ordered by opcode.
// The fields in order are:
//   opcode
//   a boolean indicating if the instruction produces a result ID
//   a boolean indicating if the instruction result ID has a type
//   operands, an IndexRange into kOperandSpans
//   opcode name (without the 'Op' prefix), a character-counting IndexRange into kStrings
//   aliases, an IndexRange into kAliasSpans
//   capabilities, an IndexRange into kCapabilitySpans
//   extensions, as an IndexRange into kExtensionSpans
//   version, first version of SPIR-V that has it
//   lastVersion, last version of SPIR-V that has it
static const std::array<InstructionDesc, 899> kInstructionDesc{{
  {spv::Op::OpNop, false, false, IR(0, 0), IR(31438, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpUndef, true, true, IR(39, 2), IR(31494, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpSourceContinued, false, false, IR(11, 1), IR(31500, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpSource, false, false, IR(41, 4), IR(31619, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpSourceExtension, false, false, IR(11, 1), IR(31626, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpName, false, false, IR(45, 2), IR(31642, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpMemberName, false, false, IR(47, 3), IR(31647, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpString, true, false, IR(50, 2), IR(31658, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpLine, false, false, IR(52, 3), IR(31665, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpExtension, false, false, IR(11, 1), IR(31670, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kExtension},
  {spv::Op::OpExtInstImport, true, false, IR(50, 2), IR(31680, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kExtension},
  {spv::Op::OpExtInst, true, true, IR(55, 4), IR(31740, 8), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kExtension},
  {spv::Op::OpMemoryModel, false, false, IR(59, 2), IR(31812, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpEntryPoint, false, false, IR(61, 4), IR(31886, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpExecutionMode, false, false, IR(65, 2), IR(31929, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpCapability, false, false, IR(67, 1), IR(31971, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpTypeVoid, true, false, IR(68, 1), IR(31982, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeBool, true, false, IR(68, 1), IR(31991, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeInt, true, false, IR(69, 3), IR(32000, 8), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeFloat, true, false, IR(72, 3), IR(32045, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeVector, true, false, IR(75, 3), IR(32055, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeMatrix, true, false, IR(75, 3), IR(32066, 11), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeImage, true, false, IR(78, 9), IR(32190, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeSampler, true, false, IR(68, 1), IR(32200, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeSampledImage, true, false, IR(87, 2), IR(32212, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeArray, true, false, IR(89, 3), IR(32229, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeRuntimeArray, true, false, IR(87, 2), IR(32239, 17), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeStruct, true, false, IR(92, 2), IR(32256, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeOpaque, true, false, IR(50, 2), IR(32267, 11), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypePointer, true, false, IR(94, 3), IR(32309, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeFunction, true, false, IR(97, 3), IR(32321, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeEvent, true, false, IR(68, 1), IR(32334, 10), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeDeviceEvent, true, false, IR(68, 1), IR(32344, 16), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeReserveId, true, false, IR(68, 1), IR(32360, 14), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeQueue, true, false, IR(68, 1), IR(32374, 10), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypePipe, true, false, IR(100, 2), IR(32384, 9), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeForwardPointer, false, false, IR(102, 2), IR(32393, 19), IR(0, 0), IR(230, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpConstantTrue, true, true, IR(39, 2), IR(32412, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstantFalse, true, true, IR(39, 2), IR(32425, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstant, true, true, IR(104, 3), IR(19444, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstantComposite, true, true, IR(107, 3), IR(32477, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstantSampler, true, true, IR(110, 5), IR(32573, 16), IR(0, 0), IR(232, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstantNull, true, true, IR(39, 2), IR(32589, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantTrue, true, true, IR(39, 2), IR(32602, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantFalse, true, true, IR(39, 2), IR(32619, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstant, true, true, IR(104, 3), IR(32637, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantComposite, true, true, IR(107, 3), IR(32650, 22), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantOp, true, true, IR(115, 3), IR(32713, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpFunction, true, true, IR(118, 4), IR(30719, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpFunctionParameter, true, true, IR(39, 2), IR(32762, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpFunctionEnd, false, false, IR(0, 0), IR(32780, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpFunctionCall, true, true, IR(122, 4), IR(32792, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpVariable, true, true, IR(126, 4), IR(32805, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpImageTexelPointer, true, true, IR(130, 5), IR(32814, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpLoad, true, true, IR(135, 4), IR(32872, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpStore, false, false, IR(139, 3), IR(32877, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCopyMemory, false, false, IR(142, 4), IR(32883, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCopyMemorySized, false, false, IR(146, 5), IR(32894, 16), IR(0, 0), IR(233, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpAccessChain, true, true, IR(122, 4), IR(32910, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpInBoundsAccessChain, true, true, IR(122, 4), IR(32922, 20), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpPtrAccessChain, true, true, IR(151, 5), IR(32942, 15), IR(0, 0), IR(235, 4), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpArrayLength, true, true, IR(156, 4), IR(32957, 12), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpGenericPtrMemSemantics, true, true, IR(160, 3), IR(32969, 23), IR(0, 0), IR(224, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpInBoundsPtrAccessChain, true, true, IR(151, 5), IR(32992, 23), IR(0, 0), IR(1, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpDecorate, false, false, IR(163, 2), IR(33043, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpMemberDecorate, false, false, IR(165, 3), IR(33052, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpDecorationGroup, true, false, IR(68, 1), IR(33067, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpGroupDecorate, false, false, IR(168, 2), IR(33083, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpGroupMemberDecorate, false, false, IR(170, 2), IR(33142, 20), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpVectorExtractDynamic, true, true, IR(172, 4), IR(33162, 21), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpVectorInsertDynamic, true, true, IR(130, 5), IR(33183, 20), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpVectorShuffle, true, true, IR(176, 5), IR(33203, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpCompositeConstruct, true, true, IR(107, 3), IR(33217, 19), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpCompositeExtract, true, true, IR(181, 4), IR(33236, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpCompositeInsert, true, true, IR(176, 5), IR(33253, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpCopyObject, true, true, IR(160, 3), IR(33269, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpTranspose, true, true, IR(160, 3), IR(33280, 10), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpSampledImage, true, true, IR(172, 4), IR(33290, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleImplicitLod, true, true, IR(185, 5), IR(33335, 23), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleExplicitLod, true, true, IR(190, 5), IR(33381, 23), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleDrefImplicitLod, true, true, IR(195, 6), IR(33404, 27), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleDrefExplicitLod, true, true, IR(201, 6), IR(33431, 27), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleProjImplicitLod, true, true, IR(185, 5), IR(33458, 27), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleProjExplicitLod, true, true, IR(190, 5), IR(33485, 27), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleProjDrefImplicitLod, true, true, IR(195, 6), IR(33512, 31), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleProjDrefExplicitLod, true, true, IR(201, 6), IR(33543, 31), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageFetch, true, true, IR(185, 5), IR(33574, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageGather, true, true, IR(195, 6), IR(33585, 12), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageDrefGather, true, true, IR(195, 6), IR(33597, 16), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageRead, true, true, IR(185, 5), IR(33613, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageWrite, false, false, IR(207, 4), IR(33623, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImage, true, true, IR(160, 3), IR(30763, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQueryFormat, true, true, IR(160, 3), IR(33634, 17), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQueryOrder, true, true, IR(160, 3), IR(33651, 16), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQuerySizeLod, true, true, IR(172, 4), IR(33667, 18), IR(0, 0), IR(239, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQuerySize, true, true, IR(160, 3), IR(33685, 15), IR(0, 0), IR(239, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQueryLod, true, true, IR(172, 4), IR(33700, 14), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQueryLevels, true, true, IR(160, 3), IR(33714, 17), IR(0, 0), IR(239, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQuerySamples, true, true, IR(160, 3), IR(33731, 18), IR(0, 0), IR(239, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpConvertFToU, true, true, IR(160, 3), IR(33749, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertFToS, true, true, IR(160, 3), IR(33761, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertSToF, true, true, IR(160, 3), IR(33773, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertUToF, true, true, IR(160, 3), IR(33785, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpUConvert, true, true, IR(160, 3), IR(33797, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpSConvert, true, true, IR(160, 3), IR(33806, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpFConvert, true, true, IR(160, 3), IR(33815, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpQuantizeToF16, true, true, IR(160, 3), IR(33824, 14), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertPtrToU, true, true, IR(160, 3), IR(33838, 14), IR(0, 0), IR(230, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpSatConvertSToU, true, true, IR(160, 3), IR(33852, 15), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpSatConvertUToS, true, true, IR(160, 3), IR(33867, 15), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertUToPtr, true, true, IR(160, 3), IR(33882, 14), IR(0, 0), IR(230, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpPtrCastToGeneric, true, true, IR(160, 3), IR(33896, 17), IR(0, 0), IR(224, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpGenericCastToPtr, true, true, IR(160, 3), IR(33913, 17), IR(0, 0), IR(224, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpGenericCastToPtrExplicit, true, true, IR(211, 4), IR(33930, 25), IR(0, 0), IR(224, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpBitcast, true, true, IR(160, 3), IR(33955, 8), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpSNegate, true, true, IR(160, 3), IR(33963, 8), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFNegate, true, true, IR(160, 3), IR(33971, 8), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpIAdd, true, true, IR(172, 4), IR(33979, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFAdd, true, true, IR(172, 4), IR(33984, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpISub, true, true, IR(172, 4), IR(33989, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFSub, true, true, IR(172, 4), IR(33994, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpIMul, true, true, IR(172, 4), IR(33999, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFMul, true, true, IR(172, 4), IR(34004, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpUDiv, true, true, IR(172, 4), IR(34009, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSDiv, true, true, IR(172, 4), IR(34014, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFDiv, true, true, IR(172, 4), IR(34019, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpUMod, true, true, IR(172, 4), IR(34024, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSRem, true, true, IR(172, 4), IR(34029, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSMod, true, true, IR(172, 4), IR(34034, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFRem, true, true, IR(172, 4), IR(34039, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFMod, true, true, IR(172, 4), IR(34044, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpVectorTimesScalar, true, true, IR(172, 4), IR(34049, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpMatrixTimesScalar, true, true, IR(172, 4), IR(34067, 18), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpVectorTimesMatrix, true, true, IR(172, 4), IR(34085, 18), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpMatrixTimesVector, true, true, IR(172, 4), IR(34103, 18), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpMatrixTimesMatrix, true, true, IR(172, 4), IR(34121, 18), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpOuterProduct, true, true, IR(172, 4), IR(34139, 13), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpDot, true, true, IR(172, 4), IR(34152, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpIAddCarry, true, true, IR(172, 4), IR(34156, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpISubBorrow, true, true, IR(172, 4), IR(34166, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpUMulExtended, true, true, IR(172, 4), IR(34177, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSMulExtended, true, true, IR(172, 4), IR(34190, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpAny, true, true, IR(160, 3), IR(34203, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpAll, true, true, IR(160, 3), IR(34207, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpIsNan, true, true, IR(160, 3), IR(34211, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpIsInf, true, true, IR(160, 3), IR(34217, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpIsFinite, true, true, IR(160, 3), IR(34223, 9), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpIsNormal, true, true, IR(160, 3), IR(34232, 9), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSignBitSet, true, true, IR(160, 3), IR(34241, 11), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLessOrGreater, true, true, IR(172, 4), IR(34252, 14), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), SPV_SPIRV_VERSION_WORD(1,5), PrintingClass::kRelational_and_Logical},
  {spv::Op::OpOrdered, true, true, IR(172, 4), IR(34266, 8), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpUnordered, true, true, IR(172, 4), IR(34274, 10), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLogicalEqual, true, true, IR(172, 4), IR(34284, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLogicalNotEqual, true, true, IR(172, 4), IR(34297, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLogicalOr, true, true, IR(172, 4), IR(34313, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLogicalAnd, true, true, IR(172, 4), IR(34323, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLogicalNot, true, true, IR(160, 3), IR(34334, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSelect, true, true, IR(130, 5), IR(34345, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpIEqual, true, true, IR(172, 4), IR(34352, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpINotEqual, true, true, IR(172, 4), IR(34359, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpUGreaterThan, true, true, IR(172, 4), IR(34369, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSGreaterThan, true, true, IR(172, 4), IR(34382, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpUGreaterThanEqual, true, true, IR(172, 4), IR(34395, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSGreaterThanEqual, true, true, IR(172, 4), IR(34413, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpULessThan, true, true, IR(172, 4), IR(34431, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSLessThan, true, true, IR(172, 4), IR(34441, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpULessThanEqual, true, true, IR(172, 4), IR(34451, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSLessThanEqual, true, true, IR(172, 4), IR(34466, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdEqual, true, true, IR(172, 4), IR(34481, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordEqual, true, true, IR(172, 4), IR(34491, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdNotEqual, true, true, IR(172, 4), IR(34503, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordNotEqual, true, true, IR(172, 4), IR(34516, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdLessThan, true, true, IR(172, 4), IR(34531, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordLessThan, true, true, IR(172, 4), IR(34544, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdGreaterThan, true, true, IR(172, 4), IR(34559, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordGreaterThan, true, true, IR(172, 4), IR(34575, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdLessThanEqual, true, true, IR(172, 4), IR(34593, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordLessThanEqual, true, true, IR(172, 4), IR(34611, 20), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdGreaterThanEqual, true, true, IR(172, 4), IR(34631, 21), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordGreaterThanEqual, true, true, IR(172, 4), IR(34652, 23), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpShiftRightLogical, true, true, IR(172, 4), IR(34675, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpShiftRightArithmetic, true, true, IR(172, 4), IR(34693, 21), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpShiftLeftLogical, true, true, IR(172, 4), IR(34714, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitwiseOr, true, true, IR(172, 4), IR(34731, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitwiseXor, true, true, IR(172, 4), IR(34741, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitwiseAnd, true, true, IR(172, 4), IR(34752, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpNot, true, true, IR(160, 3), IR(34763, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitFieldInsert, true, true, IR(215, 6), IR(34767, 15), IR(0, 0), IR(242, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitFieldSExtract, true, true, IR(130, 5), IR(34782, 17), IR(0, 0), IR(242, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitFieldUExtract, true, true, IR(130, 5), IR(34799, 17), IR(0, 0), IR(242, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitReverse, true, true, IR(160, 3), IR(34816, 11), IR(0, 0), IR(242, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitCount, true, true, IR(160, 3), IR(34827, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpDPdx, true, true, IR(160, 3), IR(34836, 5), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpDPdy, true, true, IR(160, 3), IR(34841, 5), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpFwidth, true, true, IR(160, 3), IR(34846, 7), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpDPdxFine, true, true, IR(160, 3), IR(34853, 9), IR(0, 0), IR(244, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpDPdyFine, true, true, IR(160, 3), IR(34862, 9), IR(0, 0), IR(244, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpFwidthFine, true, true, IR(160, 3), IR(34871, 11), IR(0, 0), IR(244, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpDPdxCoarse, true, true, IR(160, 3), IR(34882, 11), IR(0, 0), IR(244, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpDPdyCoarse, true, true, IR(160, 3), IR(34893, 11), IR(0, 0), IR(244, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpFwidthCoarse, true, true, IR(160, 3), IR(34904, 13), IR(0, 0), IR(244, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpEmitVertex, false, false, IR(0, 0), IR(34917, 11), IR(0, 0), IR(72, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPrimitive},
  {spv::Op::OpEndPrimitive, false, false, IR(0, 0), IR(34928, 13), IR(0, 0), IR(72, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPrimitive},
  {spv::Op::OpEmitStreamVertex, false, false, IR(10, 1), IR(34941, 17), IR(0, 0), IR(129, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPrimitive},
  {spv::Op::OpEndStreamPrimitive, false, false, IR(10, 1), IR(34958, 19), IR(0, 0), IR(129, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPrimitive},
  {spv::Op::OpControlBarrier, false, false, IR(221, 3), IR(35014, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpMemoryBarrier, false, false, IR(224, 2), IR(35029, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpAtomicLoad, true, true, IR(226, 5), IR(35043, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicStore, false, false, IR(231, 4), IR(35054, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicExchange, true, true, IR(235, 6), IR(35066, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicCompareExchange, true, true, IR(241, 8), IR(35081, 22), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicCompareExchangeWeak, true, true, IR(241, 8), IR(35103, 26), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), SPV_SPIRV_VERSION_WORD(1,3), PrintingClass::kAtomic},
  {spv::Op::OpAtomicIIncrement, true, true, IR(226, 5), IR(35129, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicIDecrement, true, true, IR(226, 5), IR(35146, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicIAdd, true, true, IR(235, 6), IR(35163, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicISub, true, true, IR(235, 6), IR(35174, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicSMin, true, true, IR(235, 6), IR(35185, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicUMin, true, true, IR(235, 6), IR(35196, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicSMax, true, true, IR(235, 6), IR(35207, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicUMax, true, true, IR(235, 6), IR(35218, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicAnd, true, true, IR(235, 6), IR(35229, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicOr, true, true, IR(235, 6), IR(35239, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicXor, true, true, IR(235, 6), IR(35248, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpPhi, true, true, IR(107, 3), IR(35258, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpLoopMerge, false, false, IR(249, 3), IR(35292, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpSelectionMerge, false, false, IR(252, 2), IR(35337, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpLabel, true, false, IR(68, 1), IR(35352, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpBranch, false, false, IR(10, 1), IR(35358, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpBranchConditional, false, false, IR(254, 4), IR(35365, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpSwitch, false, false, IR(258, 3), IR(35428, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpKill, false, false, IR(0, 0), IR(35435, 5), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpReturn, false, false, IR(0, 0), IR(35440, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpReturnValue, false, false, IR(10, 1), IR(35447, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpUnreachable, false, false, IR(0, 0), IR(35459, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpLifetimeStart, false, false, IR(261, 2), IR(35471, 14), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpLifetimeStop, false, false, IR(261, 2), IR(35485, 13), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpGroupAsyncCopy, true, true, IR(263, 8), IR(35498, 15), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupWaitEvents, false, false, IR(271, 3), IR(35513, 16), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupAll, true, true, IR(274, 4), IR(35529, 9), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupAny, true, true, IR(274, 4), IR(35538, 9), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupBroadcast, true, true, IR(278, 5), IR(35547, 15), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupIAdd, true, true, IR(283, 5), IR(35595, 10), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFAdd, true, true, IR(283, 5), IR(35605, 10), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFMin, true, true, IR(283, 5), IR(35615, 10), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupUMin, true, true, IR(283, 5), IR(35625, 10), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupSMin, true, true, IR(283, 5), IR(35635, 10), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFMax, true, true, IR(283, 5), IR(35645, 10), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupUMax, true, true, IR(283, 5), IR(35655, 10), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupSMax, true, true, IR(283, 5), IR(35665, 10), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpReadPipe, true, true, IR(215, 6), IR(35675, 9), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpWritePipe, true, true, IR(215, 6), IR(35684, 10), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpReservedReadPipe, true, true, IR(288, 8), IR(35694, 17), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpReservedWritePipe, true, true, IR(288, 8), IR(35711, 18), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpReserveReadPipePackets, true, true, IR(215, 6), IR(35729, 23), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpReserveWritePipePackets, true, true, IR(215, 6), IR(35752, 24), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpCommitReadPipe, false, false, IR(296, 4), IR(35776, 15), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpCommitWritePipe, false, false, IR(296, 4), IR(35791, 16), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpIsValidReserveId, true, true, IR(160, 3), IR(35807, 17), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGetNumPipePackets, true, true, IR(130, 5), IR(35824, 18), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGetMaxPipePackets, true, true, IR(130, 5), IR(35842, 18), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGroupReserveReadPipePackets, true, true, IR(300, 7), IR(35860, 28), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGroupReserveWritePipePackets, true, true, IR(300, 7), IR(35888, 29), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGroupCommitReadPipe, false, false, IR(307, 5), IR(35917, 20), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGroupCommitWritePipe, false, false, IR(307, 5), IR(35937, 21), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpEnqueueMarker, true, true, IR(215, 6), IR(35958, 14), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpEnqueueKernel, true, true, IR(312, 13), IR(35972, 14), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetKernelNDrangeSubGroupCount, true, true, IR(325, 7), IR(35986, 30), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetKernelNDrangeMaxSubGroupSize, true, true, IR(325, 7), IR(36016, 32), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetKernelWorkGroupSize, true, true, IR(215, 6), IR(36048, 23), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetKernelPreferredWorkGroupSizeMultiple, true, true, IR(215, 6), IR(36071, 40), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpRetainEvent, false, false, IR(10, 1), IR(36111, 12), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpReleaseEvent, false, false, IR(10, 1), IR(36123, 13), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpCreateUserEvent, true, true, IR(39, 2), IR(36136, 16), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpIsValidEvent, true, true, IR(160, 3), IR(36152, 13), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpSetUserEventStatus, false, false, IR(36, 2), IR(36165, 19), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpCaptureEventProfilingInfo, false, false, IR(33, 3), IR(36184, 26), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetDefaultQueue, true, true, IR(39, 2), IR(36210, 16), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpBuildNDRange, true, true, IR(130, 5), IR(36226, 13), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpImageSparseSampleImplicitLod, true, true, IR(185, 5), IR(36239, 29), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleExplicitLod, true, true, IR(190, 5), IR(36268, 29), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleDrefImplicitLod, true, true, IR(195, 6), IR(36297, 33), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleDrefExplicitLod, true, true, IR(201, 6), IR(36330, 33), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleProjImplicitLod, true, true, IR(185, 5), IR(36363, 33), IR(0, 0), IR(246, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleProjExplicitLod, true, true, IR(190, 5), IR(36396, 33), IR(0, 0), IR(246, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleProjDrefImplicitLod, true, true, IR(195, 6), IR(36429, 37), IR(0, 0), IR(246, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleProjDrefExplicitLod, true, true, IR(201, 6), IR(36466, 37), IR(0, 0), IR(246, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseFetch, true, true, IR(185, 5), IR(36503, 17), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseGather, true, true, IR(195, 6), IR(36520, 18), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseDrefGather, true, true, IR(195, 6), IR(36538, 22), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseTexelsResident, true, true, IR(160, 3), IR(36560, 26), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpNoLine, false, false, IR(0, 0), IR(36586, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpAtomicFlagTestAndSet, true, true, IR(226, 5), IR(36593, 21), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicFlagClear, false, false, IR(332, 3), IR(36614, 16), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpImageSparseRead, true, true, IR(185, 5), IR(36630, 16), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpSizeOf, true, true, IR(160, 3), IR(36646, 7), IR(0, 0), IR(1, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpTypePipeStorage, true, false, IR(68, 1), IR(36653, 16), IR(0, 0), IR(247, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpConstantPipeStorage, true, true, IR(335, 5), IR(36669, 20), IR(0, 0), IR(247, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpCreatePipeFromPipeStorage, true, true, IR(160, 3), IR(36689, 26), IR(0, 0), IR(247, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGetKernelLocalSizeForSubgroupCount, true, true, IR(325, 7), IR(36715, 35), IR(0, 0), IR(171, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetKernelMaxNumSubgroups, true, true, IR(215, 6), IR(36750, 25), IR(0, 0), IR(171, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpTypeNamedBarrier, true, false, IR(68, 1), IR(36775, 17), IR(0, 0), IR(248, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpNamedBarrierInitialize, true, true, IR(160, 3), IR(36792, 23), IR(0, 0), IR(248, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpMemoryNamedBarrier, false, false, IR(332, 3), IR(36815, 19), IR(0, 0), IR(248, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpModuleProcessed, false, false, IR(11, 1), IR(36834, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpExecutionModeId, false, false, IR(65, 2), IR(36850, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,2), 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpDecorateId, false, false, IR(163, 2), IR(36866, 11), IR(0, 0), IR(1, 0), IR(215, 1), SPV_SPIRV_VERSION_WORD(1,2), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpGroupNonUniformElect, true, true, IR(340, 3), IR(36877, 21), IR(0, 0), IR(79, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformAll, true, true, IR(274, 4), IR(36898, 19), IR(0, 0), IR(249, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformAny, true, true, IR(274, 4), IR(36917, 19), IR(0, 0), IR(249, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformAllEqual, true, true, IR(274, 4), IR(36936, 24), IR(0, 0), IR(249, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBroadcast, true, true, IR(278, 5), IR(36960, 25), IR(0, 0), IR(250, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBroadcastFirst, true, true, IR(274, 4), IR(36985, 30), IR(0, 0), IR(250, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBallot, true, true, IR(274, 4), IR(7374, 22), IR(0, 0), IR(250, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformInverseBallot, true, true, IR(274, 4), IR(37015, 29), IR(0, 0), IR(250, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBallotBitExtract, true, true, IR(278, 5), IR(37044, 32), IR(0, 0), IR(250, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBallotBitCount, true, true, IR(283, 5), IR(37076, 30), IR(0, 0), IR(250, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBallotFindLSB, true, true, IR(274, 4), IR(37106, 29), IR(0, 0), IR(250, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBallotFindMSB, true, true, IR(274, 4), IR(37135, 29), IR(0, 0), IR(250, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformShuffle, true, true, IR(278, 5), IR(10656, 23), IR(0, 0), IR(251, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformShuffleXor, true, true, IR(278, 5), IR(37164, 26), IR(0, 0), IR(251, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformShuffleUp, true, true, IR(278, 5), IR(37190, 25), IR(0, 0), IR(252, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformShuffleDown, true, true, IR(278, 5), IR(37215, 27), IR(0, 0), IR(252, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformIAdd, true, true, IR(343, 6), IR(37242, 20), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformFAdd, true, true, IR(343, 6), IR(37262, 20), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformIMul, true, true, IR(343, 6), IR(37282, 20), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformFMul, true, true, IR(343, 6), IR(37302, 20), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformSMin, true, true, IR(343, 6), IR(37322, 20), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformUMin, true, true, IR(343, 6), IR(37342, 20), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformFMin, true, true, IR(343, 6), IR(37362, 20), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformSMax, true, true, IR(343, 6), IR(37382, 20), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformUMax, true, true, IR(343, 6), IR(37402, 20), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformFMax, true, true, IR(343, 6), IR(37422, 20), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBitwiseAnd, true, true, IR(343, 6), IR(37442, 26), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBitwiseOr, true, true, IR(343, 6), IR(37468, 25), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBitwiseXor, true, true, IR(343, 6), IR(37493, 26), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformLogicalAnd, true, true, IR(343, 6), IR(37519, 26), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformLogicalOr, true, true, IR(343, 6), IR(37545, 25), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformLogicalXor, true, true, IR(343, 6), IR(37570, 26), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformQuadBroadcast, true, true, IR(278, 5), IR(37596, 29), IR(0, 0), IR(256, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformQuadSwap, true, true, IR(278, 5), IR(37625, 24), IR(0, 0), IR(256, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpCopyLogical, true, true, IR(160, 3), IR(37649, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpPtrEqual, true, true, IR(172, 4), IR(37661, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpPtrNotEqual, true, true, IR(172, 4), IR(37670, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpPtrDiff, true, true, IR(172, 4), IR(37682, 8), IR(0, 0), IR(257, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpColorAttachmentReadEXT, true, true, IR(349, 4), IR(37690, 23), IR(0, 0), IR(163, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpDepthAttachmentReadEXT, true, true, IR(353, 3), IR(37713, 23), IR(0, 0), IR(172, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpStencilAttachmentReadEXT, true, true, IR(353, 3), IR(37736, 25), IR(0, 0), IR(173, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpTypeTensorARM, true, false, IR(356, 4), IR(37761, 14), IR(0, 0), IR(229, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTensorReadARM, true, true, IR(360, 5), IR(37817, 14), IR(0, 0), IR(229, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kTensor},
  {spv::Op::OpTensorWriteARM, false, false, IR(365, 4), IR(37831, 15), IR(0, 0), IR(229, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kTensor},
  {spv::Op::OpTensorQuerySizeARM, true, true, IR(172, 4), IR(37846, 19), IR(0, 0), IR(229, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kTensor},
  {spv::Op::OpGraphConstantARM, true, true, IR(369, 3), IR(37865, 17), IR(0, 0), IR(260, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpGraphEntryPointARM, false, false, IR(372, 3), IR(37882, 19), IR(0, 0), IR(260, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpGraphARM, true, true, IR(39, 2), IR(10947, 9), IR(0, 0), IR(260, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpGraphInputARM, true, true, IR(122, 4), IR(37901, 14), IR(0, 0), IR(260, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpGraphSetOutputARM, false, false, IR(375, 3), IR(37915, 18), IR(0, 0), IR(260, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpGraphEndARM, false, false, IR(0, 0), IR(37933, 12), IR(0, 0), IR(260, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpTypeGraphARM, true, false, IR(378, 3), IR(37945, 13), IR(0, 0), IR(260, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpBitcastExtractEXT, true, true, IR(172, 4), IR(11094, 18), IR(0, 0), IR(261, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpTerminateInvocation, false, false, IR(0, 0), IR(37958, 20), IR(0, 0), IR(3, 1), IR(225, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpTypeUntypedPointerKHR, true, false, IR(381, 2), IR(37978, 22), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpUntypedVariableKHR, true, true, IR(383, 5), IR(38000, 19), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpUntypedAccessChainKHR, true, true, IR(151, 5), IR(38019, 22), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpUntypedInBoundsAccessChainKHR, true, true, IR(151, 5), IR(38041, 30), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpSubgroupBallotKHR, true, true, IR(160, 3), IR(7135, 18), IR(0, 0), IR(262, 1), IR(2, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupFirstInvocationKHR, true, true, IR(160, 3), IR(38071, 27), IR(0, 0), IR(262, 1), IR(2, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpUntypedPtrAccessChainKHR, true, true, IR(388, 6), IR(38098, 25), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpUntypedInBoundsPtrAccessChainKHR, true, true, IR(388, 6), IR(38123, 33), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpUntypedArrayLengthKHR, true, true, IR(394, 5), IR(38156, 22), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpUntypedPrefetchKHR, false, false, IR(399, 5), IR(38178, 19), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpFmaKHR, true, true, IR(130, 5), IR(38197, 7), IR(0, 0), IR(263, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSubgroupAllKHR, true, true, IR(160, 3), IR(38204, 15), IR(0, 0), IR(264, 1), IR(42, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupAnyKHR, true, true, IR(160, 3), IR(38219, 15), IR(0, 0), IR(264, 1), IR(42, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupAllEqualKHR, true, true, IR(160, 3), IR(38234, 20), IR(0, 0), IR(264, 1), IR(42, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupNonUniformRotateKHR, true, true, IR(404, 6), IR(16248, 25), IR(0, 0), IR(265, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupReadInvocationKHR, true, true, IR(172, 4), IR(38254, 26), IR(0, 0), IR(262, 1), IR(2, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpExtInstWithForwardRefsKHR, true, true, IR(410, 5), IR(38280, 26), IR(0, 0), IR(1, 0), IR(226, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kExtension},
  {spv::Op::OpUntypedGroupAsyncCopyKHR, true, true, IR(415, 11), IR(38306, 25), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpTraceRayKHR, false, false, IR(426, 11), IR(38331, 12), IR(0, 0), IR(62, 1), IR(28, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpExecuteCallableKHR, false, false, IR(36, 2), IR(38343, 19), IR(0, 0), IR(62, 1), IR(28, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertUToAccelerationStructureKHR, true, true, IR(160, 3), IR(38362, 35), IR(0, 0), IR(266, 2), IR(227, 2), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIgnoreIntersectionKHR, false, false, IR(0, 0), IR(38397, 22), IR(0, 0), IR(62, 1), IR(28, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTerminateRayKHR, false, false, IR(0, 0), IR(38419, 16), IR(0, 0), IR(62, 1), IR(28, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpSDot, true, true, IR(437, 5), IR(38482, 5), IR(196, 1), IR(268, 1), IR(161, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpUDot, true, true, IR(437, 5), IR(38495, 5), IR(197, 1), IR(268, 1), IR(161, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSUDot, true, true, IR(437, 5), IR(38508, 6), IR(198, 1), IR(268, 1), IR(161, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSDotAccSat, true, true, IR(442, 6), IR(38523, 11), IR(199, 1), IR(268, 1), IR(161, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpUDotAccSat, true, true, IR(442, 6), IR(38548, 11), IR(200, 1), IR(268, 1), IR(161, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSUDotAccSat, true, true, IR(442, 6), IR(38573, 12), IR(201, 1), IR(268, 1), IR(161, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpTypeCooperativeMatrixKHR, true, false, IR(448, 6), IR(38600, 25), IR(0, 0), IR(89, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpCooperativeMatrixLoadKHR, true, true, IR(454, 6), IR(38625, 25), IR(0, 0), IR(89, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCooperativeMatrixStoreKHR, false, false, IR(460, 5), IR(38650, 26), IR(0, 0), IR(89, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCooperativeMatrixMulAddKHR, true, true, IR(465, 6), IR(38730, 27), IR(0, 0), IR(89, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpCooperativeMatrixLengthKHR, true, true, IR(160, 3), IR(38757, 27), IR(0, 0), IR(89, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpConstantCompositeReplicateEXT, true, true, IR(160, 3), IR(38784, 30), IR(0, 0), IR(269, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantCompositeReplicateEXT, true, true, IR(160, 3), IR(38814, 34), IR(0, 0), IR(269, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpCompositeConstructReplicateEXT, true, true, IR(160, 3), IR(38848, 31), IR(0, 0), IR(269, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpTypeRayQueryKHR, true, false, IR(68, 1), IR(38879, 16), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpRayQueryInitializeKHR, false, false, IR(471, 8), IR(38895, 22), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryTerminateKHR, false, false, IR(10, 1), IR(38917, 21), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGenerateIntersectionKHR, false, false, IR(36, 2), IR(38938, 32), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryConfirmIntersectionKHR, false, false, IR(10, 1), IR(38970, 31), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryProceedKHR, true, true, IR(160, 3), IR(39001, 19), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionTypeKHR, true, true, IR(172, 4), IR(39020, 31), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpImageSampleWeightedQCOM, true, true, IR(130, 5), IR(39051, 24), IR(0, 0), IR(270, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBoxFilterQCOM, true, true, IR(130, 5), IR(39075, 19), IR(0, 0), IR(271, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBlockMatchSSDQCOM, true, true, IR(325, 7), IR(39094, 23), IR(0, 0), IR(272, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBlockMatchSADQCOM, true, true, IR(325, 7), IR(39117, 23), IR(0, 0), IR(272, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpBitCastArrayQCOM, true, true, IR(160, 3), IR(39140, 17), IR(0, 0), IR(273, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpImageBlockMatchWindowSSDQCOM, true, true, IR(325, 7), IR(39157, 29), IR(0, 0), IR(274, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBlockMatchWindowSADQCOM, true, true, IR(325, 7), IR(39186, 29), IR(0, 0), IR(274, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBlockMatchGatherSSDQCOM, true, true, IR(325, 7), IR(39215, 29), IR(0, 0), IR(274, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBlockMatchGatherSADQCOM, true, true, IR(325, 7), IR(39244, 29), IR(0, 0), IR(274, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpBFloat16MulAddQCOM, true, true, IR(130, 5), IR(11867, 19), IR(0, 0), IR(275, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpImageVectorReadQCOM, true, true, IR(479, 6), IR(39303, 20), IR(0, 0), IR(221, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageVectorWriteQCOM, false, false, IR(485, 6), IR(39323, 21), IR(0, 0), IR(221, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpCompositeConstructCoopMatQCOM, true, true, IR(160, 3), IR(39344, 30), IR(0, 0), IR(273, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpCompositeExtractCoopMatQCOM, true, true, IR(160, 3), IR(39374, 28), IR(0, 0), IR(273, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpExtractSubArrayQCOM, true, true, IR(172, 4), IR(39402, 20), IR(0, 0), IR(273, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpImageGatherQCOM, true, true, IR(491, 7), IR(39422, 16), IR(0, 0), IR(276, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpGroupIAddNonUniformAMD, true, true, IR(283, 5), IR(39438, 23), IR(0, 0), IR(245, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFAddNonUniformAMD, true, true, IR(283, 5), IR(39461, 23), IR(0, 0), IR(245, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFMinNonUniformAMD, true, true, IR(283, 5), IR(39484, 23), IR(0, 0), IR(245, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupUMinNonUniformAMD, true, true, IR(283, 5), IR(39507, 23), IR(0, 0), IR(245, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupSMinNonUniformAMD, true, true, IR(283, 5), IR(39530, 23), IR(0, 0), IR(245, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFMaxNonUniformAMD, true, true, IR(283, 5), IR(39553, 23), IR(0, 0), IR(245, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupUMaxNonUniformAMD, true, true, IR(283, 5), IR(39576, 23), IR(0, 0), IR(245, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupSMaxNonUniformAMD, true, true, IR(283, 5), IR(39599, 23), IR(0, 0), IR(245, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpFragmentMaskFetchAMD, true, true, IR(172, 4), IR(39622, 21), IR(0, 0), IR(278, 1), IR(64, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFragmentFetchAMD, true, true, IR(130, 5), IR(39643, 17), IR(0, 0), IR(278, 1), IR(64, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpReadClockKHR, true, true, IR(340, 3), IR(39660, 13), IR(0, 0), IR(279, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpAllocateNodePayloadsAMDX, true, true, IR(278, 5), IR(39673, 25), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpEnqueueNodePayloadsAMDX, false, false, IR(10, 1), IR(39698, 24), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeNodePayloadArrayAMDX, true, false, IR(87, 2), IR(39722, 25), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFinishWritingNodePayloadAMDX, true, true, IR(160, 3), IR(39747, 29), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpNodePayloadArrayLengthAMDX, true, true, IR(160, 3), IR(39776, 27), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIsNodePayloadValidAMDX, true, true, IR(172, 4), IR(39803, 23), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConstantStringAMDX, true, false, IR(50, 2), IR(39826, 19), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpSpecConstantStringAMDX, true, false, IR(50, 2), IR(39845, 23), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpGroupNonUniformQuadAllKHR, true, true, IR(160, 3), IR(39868, 26), IR(0, 0), IR(181, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformQuadAnyKHR, true, true, IR(160, 3), IR(39894, 26), IR(0, 0), IR(181, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpTypeBufferEXT, true, false, IR(381, 2), IR(39920, 14), IR(0, 0), IR(44, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpBufferPointerEXT, true, true, IR(160, 3), IR(39934, 17), IR(0, 0), IR(44, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpAbortKHR, false, false, IR(36, 2), IR(12230, 9), IR(0, 0), IR(280, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpUntypedImageTexelPointerEXT, true, true, IR(215, 6), IR(39951, 28), IR(0, 0), IR(44, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpMemberDecorateIdEXT, false, false, IR(165, 3), IR(39979, 20), IR(0, 0), IR(44, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpConstantSizeOfEXT, true, true, IR(160, 3), IR(39999, 18), IR(0, 0), IR(44, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstantDataKHR, true, true, IR(498, 3), IR(12239, 16), IR(0, 0), IR(133, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantDataKHR, true, true, IR(498, 3), IR(40017, 20), IR(0, 0), IR(133, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpPoisonKHR, true, true, IR(39, 2), IR(40037, 10), IR(0, 0), IR(182, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpFreezeKHR, true, true, IR(160, 3), IR(40047, 10), IR(0, 0), IR(182, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpGetInstanceCustomIndexAtLevelAMDX, true, true, IR(160, 3), IR(40057, 34), IR(0, 0), IR(45, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpGetInstanceIdAtLevelAMDX, true, true, IR(160, 3), IR(40091, 25), IR(0, 0), IR(45, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpGetObjectToWorldAtLevelAMDX, true, true, IR(160, 3), IR(40116, 28), IR(0, 0), IR(45, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpGetWorldToObjectAtLevelAMDX, true, true, IR(160, 3), IR(40144, 28), IR(0, 0), IR(45, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceLevelAMDX, true, true, IR(172, 4), IR(40172, 41), IR(0, 0), IR(281, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceCustomIndexAtLevelAMDX, true, true, IR(130, 5), IR(40213, 54), IR(0, 0), IR(281, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceIdAtLevelAMDX, true, true, IR(130, 5), IR(40267, 45), IR(0, 0), IR(281, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionObjectToWorldAtLevelAMDX, true, true, IR(130, 5), IR(40312, 48), IR(0, 0), IR(281, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionWorldToObjectAtLevelAMDX, true, true, IR(130, 5), IR(40360, 48), IR(0, 0), IR(281, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordHitMotionNV, false, false, IR(501, 14), IR(40408, 27), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordHitWithIndexMotionNV, false, false, IR(515, 13), IR(40435, 36), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordMissMotionNV, false, false, IR(528, 7), IR(40471, 28), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldToObjectNV, true, true, IR(160, 3), IR(40499, 28), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectToWorldNV, true, true, IR(160, 3), IR(40527, 28), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectRayDirectionNV, true, true, IR(160, 3), IR(40555, 33), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectRayOriginNV, true, true, IR(160, 3), IR(40588, 30), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceRayMotionNV, false, false, IR(515, 13), IR(40618, 26), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetShaderRecordBufferHandleNV, true, true, IR(160, 3), IR(40644, 39), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetShaderBindingTableRecordIndexNV, true, true, IR(160, 3), IR(40683, 44), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordEmptyNV, false, false, IR(10, 1), IR(40727, 23), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceRayNV, false, false, IR(535, 12), IR(40750, 20), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordHitNV, false, false, IR(515, 13), IR(40770, 21), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordHitWithIndexNV, false, false, IR(535, 12), IR(40791, 30), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordMissNV, false, false, IR(547, 6), IR(40821, 22), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectExecuteShaderNV, false, false, IR(36, 2), IR(40843, 25), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetCurrentTimeNV, true, true, IR(160, 3), IR(40868, 26), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetAttributesNV, false, false, IR(36, 2), IR(40894, 25), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetHitKindNV, true, true, IR(160, 3), IR(40919, 22), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetPrimitiveIndexNV, true, true, IR(160, 3), IR(40941, 29), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetGeometryIndexNV, true, true, IR(160, 3), IR(40970, 28), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetInstanceIdNV, true, true, IR(160, 3), IR(40998, 25), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetInstanceCustomIndexNV, true, true, IR(160, 3), IR(41023, 34), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldRayDirectionNV, true, true, IR(160, 3), IR(41057, 32), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldRayOriginNV, true, true, IR(160, 3), IR(41089, 29), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetRayTMaxNV, true, true, IR(160, 3), IR(41118, 22), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetRayTMinNV, true, true, IR(160, 3), IR(41140, 22), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsEmptyNV, true, true, IR(160, 3), IR(41162, 19), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsHitNV, true, true, IR(160, 3), IR(41181, 17), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsMissNV, true, true, IR(160, 3), IR(41198, 18), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpReorderThreadWithHitObjectNV, false, false, IR(553, 3), IR(41216, 29), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpReorderThreadWithHintNV, false, false, IR(36, 2), IR(41245, 24), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeHitObjectNV, true, false, IR(68, 1), IR(41269, 16), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpImageSampleFootprintNV, true, true, IR(491, 7), IR(41285, 23), IR(0, 0), IR(282, 1), IR(84, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpTypeVectorIdEXT, true, false, IR(89, 3), IR(41308, 16), IR(202, 1), IR(283, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpCooperativeVectorMatrixMulNV, true, true, IR(556, 13), IR(41348, 29), IR(0, 0), IR(285, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeVectorOuterProductAccumulateNV, false, false, IR(569, 7), IR(41377, 42), IR(0, 0), IR(286, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeVectorReduceSumAccumulateNV, false, false, IR(33, 3), IR(41419, 39), IR(0, 0), IR(286, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeVectorMatrixMulAddNV, true, true, IR(576, 16), IR(41458, 32), IR(0, 0), IR(285, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixConvertUseEXT, true, true, IR(160, 3), IR(41490, 31), IR(203, 1), IR(287, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpEmitMeshTasksEXT, false, false, IR(592, 4), IR(41548, 17), IR(0, 0), IR(55, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpSetMeshOutputsEXT, false, false, IR(36, 2), IR(41565, 18), IR(0, 0), IR(55, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpGroupNonUniformPartitionEXT, true, true, IR(160, 3), IR(41583, 28), IR(204, 1), IR(207, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpWritePackedPrimitiveIndices4x8NV, false, false, IR(36, 2), IR(41638, 33), IR(0, 0), IR(52, 1), IR(18, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFetchMicroTriangleVertexPositionNV, true, true, IR(325, 7), IR(41671, 35), IR(0, 0), IR(289, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFetchMicroTriangleVertexBarycentricNV, true, true, IR(325, 7), IR(41706, 38), IR(0, 0), IR(289, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeVectorLoadNV, true, true, IR(596, 5), IR(41744, 24), IR(0, 0), IR(285, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCooperativeVectorStoreNV, false, false, IR(601, 4), IR(41768, 25), IR(0, 0), IR(285, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpHitObjectRecordFromQueryEXT, false, false, IR(605, 5), IR(41793, 28), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordMissEXT, false, false, IR(528, 7), IR(41821, 23), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordMissMotionEXT, false, false, IR(471, 8), IR(41844, 29), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetIntersectionTriangleVertexPositionsEXT, true, true, IR(160, 3), IR(41873, 51), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetRayFlagsEXT, true, true, IR(160, 3), IR(41924, 24), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectSetShaderBindingTableRecordIndexEXT, false, false, IR(36, 2), IR(41948, 45), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectReorderExecuteShaderEXT, false, false, IR(610, 4), IR(41993, 33), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceReorderExecuteEXT, false, false, IR(614, 14), IR(42026, 32), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceMotionReorderExecuteEXT, false, false, IR(628, 15), IR(42058, 38), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeHitObjectEXT, true, false, IR(68, 1), IR(42096, 17), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpReorderThreadWithHintEXT, false, false, IR(36, 2), IR(42113, 25), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpReorderThreadWithHitObjectEXT, false, false, IR(553, 3), IR(42138, 30), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceRayEXT, false, false, IR(535, 12), IR(42168, 21), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceRayMotionEXT, false, false, IR(515, 13), IR(42189, 27), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordEmptyEXT, false, false, IR(10, 1), IR(42216, 24), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectExecuteShaderEXT, false, false, IR(36, 2), IR(42240, 26), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetCurrentTimeEXT, true, true, IR(160, 3), IR(42266, 27), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetAttributesEXT, false, false, IR(36, 2), IR(42293, 26), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetHitKindEXT, true, true, IR(160, 3), IR(42319, 23), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetPrimitiveIndexEXT, true, true, IR(160, 3), IR(42342, 30), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetGeometryIndexEXT, true, true, IR(160, 3), IR(42372, 29), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetInstanceIdEXT, true, true, IR(160, 3), IR(42401, 26), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetInstanceCustomIndexEXT, true, true, IR(160, 3), IR(42427, 35), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectRayOriginEXT, true, true, IR(160, 3), IR(42462, 31), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectRayDirectionEXT, true, true, IR(160, 3), IR(42493, 34), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldRayDirectionEXT, true, true, IR(160, 3), IR(42527, 33), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldRayOriginEXT, true, true, IR(160, 3), IR(42560, 30), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectToWorldEXT, true, true, IR(160, 3), IR(42590, 29), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldToObjectEXT, true, true, IR(160, 3), IR(42619, 29), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetRayTMaxEXT, true, true, IR(160, 3), IR(42648, 23), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpReportIntersectionKHR, true, true, IR(172, 4), IR(42671, 22), IR(205, 1), IR(56, 2), IR(24, 2), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIgnoreIntersectionNV, false, false, IR(0, 0), IR(42714, 21), IR(0, 0), IR(58, 1), IR(26, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTerminateRayNV, false, false, IR(0, 0), IR(42735, 15), IR(0, 0), IR(58, 1), IR(26, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTraceNV, false, false, IR(426, 11), IR(42750, 8), IR(0, 0), IR(58, 1), IR(26, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTraceMotionNV, false, false, IR(535, 12), IR(42758, 14), IR(0, 0), IR(59, 1), IR(27, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTraceRayMotionNV, false, false, IR(535, 12), IR(42772, 17), IR(0, 0), IR(59, 1), IR(27, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionTriangleVertexPositionsKHR, true, true, IR(172, 4), IR(42789, 50), IR(0, 0), IR(290, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeAccelerationStructureKHR, true, false, IR(68, 1), IR(42839, 29), IR(206, 1), IR(291, 4), IR(229, 4), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpExecuteCallableNV, false, false, IR(36, 2), IR(42896, 18), IR(0, 0), IR(58, 1), IR(26, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionClusterIdNV, true, true, IR(172, 4), IR(42914, 35), IR(207, 1), IR(66, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetClusterIdNV, true, true, IR(160, 3), IR(42972, 24), IR(0, 0), IR(66, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetRayTMinEXT, true, true, IR(160, 3), IR(42996, 23), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetShaderBindingTableRecordIndexEXT, true, true, IR(160, 3), IR(43019, 45), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetShaderRecordBufferHandleEXT, true, true, IR(160, 3), IR(43064, 40), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsEmptyEXT, true, true, IR(160, 3), IR(43104, 20), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsHitEXT, true, true, IR(160, 3), IR(43124, 18), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsMissEXT, true, true, IR(160, 3), IR(43142, 19), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeCooperativeMatrixNV, true, false, IR(643, 5), IR(43161, 24), IR(0, 0), IR(295, 1), IR(92, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpCooperativeMatrixLoadNV, true, true, IR(648, 6), IR(43185, 24), IR(0, 0), IR(295, 1), IR(92, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixStoreNV, false, false, IR(654, 5), IR(43209, 25), IR(0, 0), IR(295, 1), IR(92, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixMulAddNV, true, true, IR(130, 5), IR(43234, 26), IR(0, 0), IR(295, 1), IR(92, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixLengthNV, true, true, IR(160, 3), IR(43260, 26), IR(0, 0), IR(295, 1), IR(92, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixGetCoordinateEXT, true, true, IR(172, 4), IR(14460, 34), IR(0, 0), IR(296, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpBeginInvocationInterlockEXT, false, false, IR(0, 0), IR(43286, 28), IR(0, 0), IR(297, 3), IR(93, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpEndInvocationInterlockEXT, false, false, IR(0, 0), IR(43314, 26), IR(0, 0), IR(297, 3), IR(93, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixReduceEXT, true, true, IR(659, 5), IR(43383, 27), IR(208, 1), IR(300, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpCooperativeMatrixLoadTensorNV, true, true, IR(664, 7), IR(43511, 30), IR(0, 0), IR(227, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCooperativeMatrixStoreTensorNV, false, false, IR(671, 5), IR(43541, 31), IR(0, 0), IR(227, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCooperativeMatrixPerElementOpEXT, true, true, IR(151, 5), IR(43572, 33), IR(209, 1), IR(301, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpTypeTensorLayoutNV, true, false, IR(89, 3), IR(43637, 19), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeTensorViewNV, true, false, IR(676, 4), IR(43656, 17), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpCreateTensorLayoutNV, true, true, IR(39, 2), IR(43673, 21), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorLayoutSetDimensionNV, true, true, IR(122, 4), IR(43694, 27), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorLayoutSetStrideNV, true, true, IR(122, 4), IR(43721, 24), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorLayoutSliceNV, true, true, IR(122, 4), IR(43745, 20), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorLayoutSetClampValueNV, true, true, IR(172, 4), IR(43765, 28), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCreateTensorViewNV, true, true, IR(39, 2), IR(43793, 19), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorViewSetDimensionNV, true, true, IR(122, 4), IR(43812, 25), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorViewSetStrideNV, true, true, IR(122, 4), IR(43837, 22), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpDemoteToHelperInvocation, false, false, IR(0, 0), IR(13814, 25), IR(47, 1), IR(303, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpIsHelperInvocationEXT, true, true, IR(39, 2), IR(43859, 22), IR(0, 0), IR(303, 1), IR(94, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorViewSetClipNV, true, true, IR(325, 7), IR(43881, 20), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorLayoutSetBlockSizeNV, true, true, IR(122, 4), IR(43901, 27), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeCooperativeVectorMatrixEXT, true, false, IR(680, 5), IR(43928, 31), IR(0, 0), IR(304, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpCooperativeMatrixTransposeNV, true, true, IR(160, 3), IR(43959, 29), IR(0, 0), IR(306, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertUToImageNV, true, true, IR(160, 3), IR(43988, 18), IR(0, 0), IR(141, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertUToSamplerNV, true, true, IR(160, 3), IR(44006, 20), IR(0, 0), IR(141, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertImageToUNV, true, true, IR(160, 3), IR(44026, 18), IR(0, 0), IR(141, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertSamplerToUNV, true, true, IR(160, 3), IR(44044, 20), IR(0, 0), IR(141, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertUToSampledImageNV, true, true, IR(160, 3), IR(44064, 25), IR(0, 0), IR(141, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertSampledImageToUNV, true, true, IR(160, 3), IR(44089, 25), IR(0, 0), IR(141, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpSamplerImageAddressingModeNV, false, false, IR(0, 1), IR(44114, 29), IR(0, 0), IR(141, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRawAccessChainNV, true, true, IR(685, 7), IR(44195, 17), IR(0, 0), IR(216, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpRayQueryGetIntersectionSpherePositionNV, true, true, IR(172, 4), IR(44212, 40), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionSphereRadiusNV, true, true, IR(172, 4), IR(44252, 38), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionLSSPositionsNV, true, true, IR(172, 4), IR(44290, 38), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionLSSRadiiNV, true, true, IR(172, 4), IR(44328, 34), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionLSSHitValueNV, true, true, IR(172, 4), IR(44362, 37), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetSpherePositionNV, true, true, IR(160, 3), IR(44399, 29), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetSphereRadiusNV, true, true, IR(160, 3), IR(44428, 27), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetLSSPositionsNV, true, true, IR(160, 3), IR(44455, 27), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetLSSRadiiNV, true, true, IR(160, 3), IR(44482, 23), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsSphereHitNV, true, true, IR(160, 3), IR(44505, 23), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsLSSHitNV, true, true, IR(160, 3), IR(44528, 20), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryIsSphereHitNV, true, true, IR(172, 4), IR(44548, 22), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryIsLSSHitNV, true, true, IR(172, 4), IR(44570, 19), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeVectorMatrixLoadEXT, true, true, IR(215, 6), IR(44589, 31), IR(0, 0), IR(111, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kCooperative_Vector},
  {spv::Op::OpCooperativeVectorMatrixMulEXT, true, true, IR(465, 6), IR(44620, 30), IR(0, 0), IR(111, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kCooperative_Vector},
  {spv::Op::OpCooperativeVectorMatrixMulAddEXT, true, true, IR(692, 7), IR(44650, 33), IR(0, 0), IR(111, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kCooperative_Vector},
  {spv::Op::OpCooperativeVectorOuterProductEXT, true, true, IR(172, 4), IR(44683, 33), IR(0, 0), IR(307, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kCooperative_Vector},
  {spv::Op::OpCooperativeVectorMatrixAccumulateEXT, false, false, IR(592, 4), IR(44716, 37), IR(0, 0), IR(307, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kCooperative_Vector},
  {spv::Op::OpSubgroupShuffleINTEL, true, true, IR(172, 4), IR(14595, 21), IR(0, 0), IR(308, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupShuffleDownINTEL, true, true, IR(130, 5), IR(44753, 25), IR(0, 0), IR(308, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupShuffleUpINTEL, true, true, IR(130, 5), IR(44778, 23), IR(0, 0), IR(308, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupShuffleXorINTEL, true, true, IR(172, 4), IR(44801, 24), IR(0, 0), IR(308, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupBlockReadINTEL, true, true, IR(160, 3), IR(44825, 23), IR(0, 0), IR(309, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupBlockWriteINTEL, false, false, IR(36, 2), IR(44848, 24), IR(0, 0), IR(309, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupImageBlockReadINTEL, true, true, IR(172, 4), IR(44872, 28), IR(0, 0), IR(310, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupImageBlockWriteINTEL, false, false, IR(33, 3), IR(44900, 29), IR(0, 0), IR(310, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupImageMediaBlockReadINTEL, true, true, IR(215, 6), IR(44929, 33), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupImageMediaBlockWriteINTEL, false, false, IR(699, 5), IR(44962, 34), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpUCountLeadingZerosINTEL, true, true, IR(160, 3), IR(44996, 24), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUCountTrailingZerosINTEL, true, true, IR(160, 3), IR(45020, 25), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpAbsISubINTEL, true, true, IR(172, 4), IR(45045, 13), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpAbsUSubINTEL, true, true, IR(172, 4), IR(45058, 13), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIAddSatINTEL, true, true, IR(172, 4), IR(45071, 13), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUAddSatINTEL, true, true, IR(172, 4), IR(45084, 13), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIAverageINTEL, true, true, IR(172, 4), IR(45097, 14), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUAverageINTEL, true, true, IR(172, 4), IR(45111, 14), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIAverageRoundedINTEL, true, true, IR(172, 4), IR(45125, 21), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUAverageRoundedINTEL, true, true, IR(172, 4), IR(45146, 21), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpISubSatINTEL, true, true, IR(172, 4), IR(45167, 13), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUSubSatINTEL, true, true, IR(172, 4), IR(45180, 13), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIMul32x16INTEL, true, true, IR(172, 4), IR(45193, 15), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUMul32x16INTEL, true, true, IR(172, 4), IR(45208, 15), IR(0, 0), IR(312, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConstantFunctionPointerINTEL, true, true, IR(160, 3), IR(45223, 29), IR(0, 0), IR(225, 1), IR(118, 1), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFunctionPointerCallINTEL, true, true, IR(107, 3), IR(45252, 25), IR(0, 0), IR(225, 1), IR(118, 1), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpAsmTargetINTEL, true, false, IR(50, 2), IR(45277, 15), IR(0, 0), IR(145, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpAsmINTEL, true, true, IR(704, 6), IR(14813, 9), IR(0, 0), IR(145, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpAsmCallINTEL, true, true, IR(122, 4), IR(45292, 13), IR(0, 0), IR(145, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpAtomicFMinEXT, true, true, IR(235, 6), IR(45305, 14), IR(0, 0), IR(313, 4), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicFMaxEXT, true, true, IR(235, 6), IR(45319, 14), IR(0, 0), IR(313, 4), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAssumeTrueKHR, false, false, IR(10, 1), IR(45333, 14), IR(0, 0), IR(317, 1), IR(122, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpExpectKHR, true, true, IR(172, 4), IR(45347, 10), IR(0, 0), IR(317, 1), IR(122, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpDecorateString, false, false, IR(163, 2), IR(45357, 15), IR(210, 1), IR(1, 0), IR(233, 2), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpMemberDecorateString, false, false, IR(165, 3), IR(45393, 21), IR(211, 1), IR(1, 0), IR(233, 2), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpVmeImageINTEL, true, true, IR(172, 4), IR(45441, 14), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeVmeImageINTEL, true, false, IR(87, 2), IR(45455, 18), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImePayloadINTEL, true, false, IR(68, 1), IR(45473, 23), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcRefPayloadINTEL, true, false, IR(68, 1), IR(45496, 23), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcSicPayloadINTEL, true, false, IR(68, 1), IR(45519, 23), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcMcePayloadINTEL, true, false, IR(68, 1), IR(45542, 23), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcMceResultINTEL, true, false, IR(68, 1), IR(45565, 22), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImeResultINTEL, true, false, IR(68, 1), IR(45587, 22), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImeResultSingleReferenceStreamoutINTEL, true, false, IR(68, 1), IR(45609, 46), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImeResultDualReferenceStreamoutINTEL, true, false, IR(68, 1), IR(45655, 44), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImeSingleReferenceStreaminINTEL, true, false, IR(68, 1), IR(45699, 39), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImeDualReferenceStreaminINTEL, true, false, IR(68, 1), IR(45738, 37), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcRefResultINTEL, true, false, IR(68, 1), IR(45775, 22), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcSicResultINTEL, true, false, IR(68, 1), IR(45797, 22), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultInterBaseMultiReferencePenaltyINTEL, true, true, IR(172, 4), IR(45819, 60), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetInterBaseMultiReferencePenaltyINTEL, true, true, IR(172, 4), IR(45879, 53), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultInterShapePenaltyINTEL, true, true, IR(172, 4), IR(45932, 47), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetInterShapePenaltyINTEL, true, true, IR(172, 4), IR(45979, 40), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultInterDirectionPenaltyINTEL, true, true, IR(172, 4), IR(46019, 51), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetInterDirectionPenaltyINTEL, true, true, IR(172, 4), IR(46070, 44), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultIntraLumaShapePenaltyINTEL, true, true, IR(172, 4), IR(46114, 51), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultInterMotionVectorCostTableINTEL, true, true, IR(172, 4), IR(46165, 56), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultHighPenaltyCostTableINTEL, true, true, IR(39, 2), IR(46221, 50), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultMediumPenaltyCostTableINTEL, true, true, IR(39, 2), IR(46271, 52), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultLowPenaltyCostTableINTEL, true, true, IR(39, 2), IR(46323, 49), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetMotionVectorCostFunctionINTEL, true, true, IR(215, 6), IR(46372, 47), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultIntraLumaModePenaltyINTEL, true, true, IR(172, 4), IR(46419, 50), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultNonDcLumaIntraPenaltyINTEL, true, true, IR(39, 2), IR(46469, 51), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultIntraChromaModeBasePenaltyINTEL, true, true, IR(39, 2), IR(46520, 56), IR(0, 0), IR(321, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetAcOnlyHaarINTEL, true, true, IR(160, 3), IR(46576, 33), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetSourceInterlacedFieldPolarityINTEL, true, true, IR(172, 4), IR(46609, 52), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetSingleReferenceInterlacedFieldPolarityINTEL, true, true, IR(172, 4), IR(46661, 61), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetDualReferenceInterlacedFieldPolaritiesINTEL, true, true, IR(130, 5), IR(46722, 61), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToImePayloadINTEL, true, true, IR(160, 3), IR(46783, 39), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToImeResultINTEL, true, true, IR(160, 3), IR(46822, 38), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToRefPayloadINTEL, true, true, IR(160, 3), IR(46860, 39), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToRefResultINTEL, true, true, IR(160, 3), IR(46899, 38), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToSicPayloadINTEL, true, true, IR(160, 3), IR(46937, 39), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToSicResultINTEL, true, true, IR(160, 3), IR(46976, 38), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetMotionVectorsINTEL, true, true, IR(160, 3), IR(47014, 36), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterDistortionsINTEL, true, true, IR(160, 3), IR(47050, 39), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetBestInterDistortionsINTEL, true, true, IR(160, 3), IR(47089, 43), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterMajorShapeINTEL, true, true, IR(160, 3), IR(47132, 38), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterMinorShapeINTEL, true, true, IR(160, 3), IR(47170, 38), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterDirectionsINTEL, true, true, IR(160, 3), IR(47208, 38), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterMotionVectorCountINTEL, true, true, IR(160, 3), IR(47246, 45), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterReferenceIdsINTEL, true, true, IR(160, 3), IR(47291, 40), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterReferenceInterlacedFieldPolaritiesINTEL, true, true, IR(130, 5), IR(47331, 62), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeInitializeINTEL, true, true, IR(130, 5), IR(47393, 30), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetSingleReferenceINTEL, true, true, IR(130, 5), IR(47423, 38), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetDualReferenceINTEL, true, true, IR(215, 6), IR(47461, 36), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeRefWindowSizeINTEL, true, true, IR(172, 4), IR(47497, 33), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeAdjustRefOffsetINTEL, true, true, IR(215, 6), IR(47530, 35), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeConvertToMcePayloadINTEL, true, true, IR(160, 3), IR(47565, 39), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetMaxMotionVectorCountINTEL, true, true, IR(172, 4), IR(47604, 43), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetUnidirectionalMixDisableINTEL, true, true, IR(160, 3), IR(47647, 47), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetEarlySearchTerminationThresholdINTEL, true, true, IR(172, 4), IR(47694, 54), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetWeightedSadINTEL, true, true, IR(172, 4), IR(47748, 34), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithSingleReferenceINTEL, true, true, IR(130, 5), IR(47782, 47), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithDualReferenceINTEL, true, true, IR(215, 6), IR(47829, 45), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithSingleReferenceStreaminINTEL, true, true, IR(215, 6), IR(47874, 55), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithDualReferenceStreaminINTEL, true, true, IR(325, 7), IR(47929, 53), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithSingleReferenceStreamoutINTEL, true, true, IR(130, 5), IR(47982, 56), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithDualReferenceStreamoutINTEL, true, true, IR(215, 6), IR(48038, 54), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithSingleReferenceStreaminoutINTEL, true, true, IR(215, 6), IR(48092, 58), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithDualReferenceStreaminoutINTEL, true, true, IR(325, 7), IR(48150, 56), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeConvertToMceResultINTEL, true, true, IR(160, 3), IR(48206, 38), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetSingleReferenceStreaminINTEL, true, true, IR(160, 3), IR(48244, 46), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetDualReferenceStreaminINTEL, true, true, IR(160, 3), IR(48290, 44), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeStripSingleReferenceStreamoutINTEL, true, true, IR(160, 3), IR(48334, 49), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeStripDualReferenceStreamoutINTEL, true, true, IR(160, 3), IR(48383, 47), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutSingleReferenceMajorShapeMotionVectorsINTEL, true, true, IR(172, 4), IR(48430, 70), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutSingleReferenceMajorShapeDistortionsINTEL, true, true, IR(172, 4), IR(48500, 68), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutSingleReferenceMajorShapeReferenceIdsINTEL, true, true, IR(172, 4), IR(48568, 69), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutDualReferenceMajorShapeMotionVectorsINTEL, true, true, IR(130, 5), IR(48637, 68), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutDualReferenceMajorShapeDistortionsINTEL, true, true, IR(130, 5), IR(48705, 66), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutDualReferenceMajorShapeReferenceIdsINTEL, true, true, IR(130, 5), IR(48771, 67), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetBorderReachedINTEL, true, true, IR(172, 4), IR(48838, 36), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetTruncatedSearchIndicationINTEL, true, true, IR(160, 3), IR(48874, 48), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetUnidirectionalEarlySearchTerminationINTEL, true, true, IR(160, 3), IR(48922, 59), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetWeightingPatternMinimumMotionVectorINTEL, true, true, IR(160, 3), IR(48981, 58), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetWeightingPatternMinimumDistortionINTEL, true, true, IR(160, 3), IR(49039, 56), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcFmeInitializeINTEL, true, true, IR(710, 9), IR(49095, 30), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcBmeInitializeINTEL, true, true, IR(719, 10), IR(49125, 30), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefConvertToMcePayloadINTEL, true, true, IR(160, 3), IR(49155, 39), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefSetBidirectionalMixDisableINTEL, true, true, IR(160, 3), IR(49194, 46), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefSetBilinearFilterEnableINTEL, true, true, IR(160, 3), IR(49240, 43), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefEvaluateWithSingleReferenceINTEL, true, true, IR(130, 5), IR(49283, 47), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefEvaluateWithDualReferenceINTEL, true, true, IR(215, 6), IR(49330, 45), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefEvaluateWithMultiReferenceINTEL, true, true, IR(130, 5), IR(49375, 46), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefEvaluateWithMultiReferenceInterlacedINTEL, true, true, IR(215, 6), IR(49421, 56), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefConvertToMceResultINTEL, true, true, IR(160, 3), IR(49477, 38), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicInitializeINTEL, true, true, IR(160, 3), IR(49515, 30), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicConfigureSkcINTEL, true, true, IR(288, 8), IR(49545, 32), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicConfigureIpeLumaINTEL, true, true, IR(719, 10), IR(49577, 36), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicConfigureIpeLumaChromaINTEL, true, true, IR(729, 13), IR(49613, 42), IR(0, 0), IR(321, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetMotionVectorMaskINTEL, true, true, IR(172, 4), IR(49655, 39), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicConvertToMcePayloadINTEL, true, true, IR(160, 3), IR(49694, 39), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetIntraLumaShapePenaltyINTEL, true, true, IR(172, 4), IR(49733, 44), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetIntraLumaModeCostFunctionINTEL, true, true, IR(215, 6), IR(49777, 48), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetIntraChromaModeCostFunctionINTEL, true, true, IR(172, 4), IR(49825, 50), IR(0, 0), IR(321, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetBilinearFilterEnableINTEL, true, true, IR(160, 3), IR(49875, 43), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetSkcForwardTransformEnableINTEL, true, true, IR(172, 4), IR(49918, 48), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetBlockBasedRawSkipSadINTEL, true, true, IR(172, 4), IR(49966, 43), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicEvaluateIpeINTEL, true, true, IR(172, 4), IR(50009, 31), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicEvaluateWithSingleReferenceINTEL, true, true, IR(130, 5), IR(50040, 47), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicEvaluateWithDualReferenceINTEL, true, true, IR(215, 6), IR(50087, 45), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicEvaluateWithMultiReferenceINTEL, true, true, IR(130, 5), IR(50132, 46), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicEvaluateWithMultiReferenceInterlacedINTEL, true, true, IR(215, 6), IR(50178, 56), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicConvertToMceResultINTEL, true, true, IR(160, 3), IR(50234, 38), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetIpeLumaShapeINTEL, true, true, IR(160, 3), IR(50272, 35), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetBestIpeLumaDistortionINTEL, true, true, IR(160, 3), IR(50307, 44), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetBestIpeChromaDistortionINTEL, true, true, IR(160, 3), IR(50351, 46), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetPackedIpeLumaModesINTEL, true, true, IR(160, 3), IR(50397, 41), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetIpeChromaModeINTEL, true, true, IR(160, 3), IR(50438, 36), IR(0, 0), IR(321, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetPackedSkcLumaCountThresholdINTEL, true, true, IR(160, 3), IR(50474, 50), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetPackedSkcLumaSumThresholdINTEL, true, true, IR(160, 3), IR(50524, 48), IR(0, 0), IR(319, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetInterRawSadsINTEL, true, true, IR(160, 3), IR(50572, 35), IR(0, 0), IR(318, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpVariableLengthArrayINTEL, true, true, IR(160, 3), IR(15051, 25), IR(0, 0), IR(323, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpSaveMemoryINTEL, true, true, IR(39, 2), IR(50607, 16), IR(0, 0), IR(323, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpRestoreMemoryINTEL, false, false, IR(10, 1), IR(50623, 19), IR(0, 0), IR(323, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpArbitraryFloatSinCosPiALTERA, true, true, IR(742, 8), IR(50642, 29), IR(212, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCastALTERA, true, true, IR(742, 8), IR(50699, 25), IR(213, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCastFromIntALTERA, true, true, IR(742, 8), IR(50748, 32), IR(214, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCastToIntALTERA, true, true, IR(742, 8), IR(50811, 30), IR(215, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatAddALTERA, true, true, IR(750, 10), IR(50870, 24), IR(216, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatSubALTERA, true, true, IR(750, 10), IR(50917, 24), IR(217, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatMulALTERA, true, true, IR(750, 10), IR(50964, 24), IR(218, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatDivALTERA, true, true, IR(750, 10), IR(51011, 24), IR(219, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatGTALTERA, true, true, IR(760, 6), IR(51058, 23), IR(220, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatGEALTERA, true, true, IR(760, 6), IR(51103, 23), IR(221, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLTALTERA, true, true, IR(760, 6), IR(51148, 23), IR(222, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLEALTERA, true, true, IR(760, 6), IR(51193, 23), IR(223, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatEQALTERA, true, true, IR(760, 6), IR(51238, 23), IR(224, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatRecipALTERA, true, true, IR(742, 8), IR(51283, 26), IR(225, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatRSqrtALTERA, true, true, IR(742, 8), IR(51334, 26), IR(226, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCbrtALTERA, true, true, IR(742, 8), IR(51385, 25), IR(227, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatHypotALTERA, true, true, IR(750, 10), IR(51434, 26), IR(228, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatSqrtALTERA, true, true, IR(742, 8), IR(51485, 25), IR(229, 1), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLogINTEL, true, true, IR(742, 8), IR(51534, 23), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLog2INTEL, true, true, IR(742, 8), IR(51557, 24), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLog10INTEL, true, true, IR(742, 8), IR(51581, 25), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLog1pINTEL, true, true, IR(742, 8), IR(51606, 25), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatExpINTEL, true, true, IR(742, 8), IR(51631, 23), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatExp2INTEL, true, true, IR(742, 8), IR(51654, 24), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatExp10INTEL, true, true, IR(742, 8), IR(51678, 25), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatExpm1INTEL, true, true, IR(742, 8), IR(51703, 25), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatSinINTEL, true, true, IR(742, 8), IR(51728, 23), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCosINTEL, true, true, IR(742, 8), IR(51751, 23), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatSinCosINTEL, true, true, IR(742, 8), IR(51774, 26), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatSinPiINTEL, true, true, IR(742, 8), IR(51800, 25), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCosPiINTEL, true, true, IR(742, 8), IR(51825, 25), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatASinINTEL, true, true, IR(742, 8), IR(51850, 24), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatASinPiINTEL, true, true, IR(742, 8), IR(51874, 26), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatACosINTEL, true, true, IR(742, 8), IR(51900, 24), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatACosPiINTEL, true, true, IR(742, 8), IR(51924, 26), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatATanINTEL, true, true, IR(742, 8), IR(51950, 24), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatATanPiINTEL, true, true, IR(742, 8), IR(51974, 26), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatATan2INTEL, true, true, IR(750, 10), IR(52000, 25), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatPowINTEL, true, true, IR(750, 10), IR(52025, 23), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatPowRINTEL, true, true, IR(750, 10), IR(52048, 24), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatPowNINTEL, true, true, IR(750, 10), IR(52072, 24), IR(0, 0), IR(324, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpLoopControlINTEL, false, false, IR(18, 1), IR(52096, 17), IR(0, 0), IR(325, 1), IR(132, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpAliasDomainDeclINTEL, true, false, IR(68, 1), IR(52113, 21), IR(0, 0), IR(151, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpAliasScopeDeclINTEL, true, false, IR(87, 2), IR(52134, 20), IR(0, 0), IR(151, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpAliasScopeListDeclINTEL, true, false, IR(92, 2), IR(52154, 24), IR(0, 0), IR(151, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpFixedSqrtALTERA, true, true, IR(742, 8), IR(52178, 16), IR(230, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedRecipALTERA, true, true, IR(742, 8), IR(52209, 17), IR(231, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedRsqrtALTERA, true, true, IR(742, 8), IR(52242, 17), IR(232, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedSinALTERA, true, true, IR(742, 8), IR(52275, 15), IR(233, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedCosALTERA, true, true, IR(742, 8), IR(52304, 15), IR(234, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedSinCosALTERA, true, true, IR(742, 8), IR(52333, 18), IR(235, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedSinPiALTERA, true, true, IR(742, 8), IR(52368, 17), IR(236, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedCosPiALTERA, true, true, IR(742, 8), IR(52401, 17), IR(237, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedSinCosPiALTERA, true, true, IR(742, 8), IR(52434, 20), IR(238, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedLogALTERA, true, true, IR(742, 8), IR(52473, 15), IR(239, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedExpALTERA, true, true, IR(742, 8), IR(52502, 15), IR(240, 1), IR(215, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpPtrCastToCrossWorkgroupALTERA, true, true, IR(160, 3), IR(52531, 30), IR(241, 1), IR(226, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpCrossWorkgroupCastToPtrALTERA, true, true, IR(160, 3), IR(52590, 30), IR(242, 1), IR(226, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpReadPipeBlockingALTERA, false, false, IR(296, 4), IR(52649, 23), IR(243, 1), IR(326, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpWritePipeBlockingALTERA, false, false, IR(296, 4), IR(52694, 24), IR(244, 1), IR(326, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFPGARegALTERA, true, true, IR(160, 3), IR(16009, 14), IR(66, 1), IR(327, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpRayQueryGetRayTMinKHR, true, true, IR(160, 3), IR(52741, 22), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetRayFlagsKHR, true, true, IR(160, 3), IR(52763, 23), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionTKHR, true, true, IR(172, 4), IR(52786, 28), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceCustomIndexKHR, true, true, IR(172, 4), IR(52814, 46), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceIdKHR, true, true, IR(172, 4), IR(52860, 37), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceShaderBindingTableRecordOffsetKHR, true, true, IR(172, 4), IR(52897, 65), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionGeometryIndexKHR, true, true, IR(172, 4), IR(52962, 40), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionPrimitiveIndexKHR, true, true, IR(172, 4), IR(53002, 41), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionBarycentricsKHR, true, true, IR(172, 4), IR(53043, 39), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionFrontFaceKHR, true, true, IR(172, 4), IR(53082, 36), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionCandidateAABBOpaqueKHR, true, true, IR(160, 3), IR(53118, 46), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionObjectRayDirectionKHR, true, true, IR(172, 4), IR(53164, 45), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionObjectRayOriginKHR, true, true, IR(172, 4), IR(53209, 42), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetWorldRayDirectionKHR, true, true, IR(160, 3), IR(53251, 32), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetWorldRayOriginKHR, true, true, IR(160, 3), IR(53283, 29), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionObjectToWorldKHR, true, true, IR(172, 4), IR(53312, 40), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionWorldToObjectKHR, true, true, IR(172, 4), IR(53352, 40), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpAtomicFAddEXT, true, true, IR(235, 6), IR(53392, 14), IR(0, 0), IR(328, 4), IR(169, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpTypeBufferSurfaceINTEL, true, false, IR(100, 2), IR(53406, 23), IR(0, 0), IR(143, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeStructContinuedINTEL, false, false, IR(766, 1), IR(53429, 25), IR(0, 0), IR(332, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpConstantCompositeContinuedINTEL, false, false, IR(766, 1), IR(53454, 32), IR(0, 0), IR(332, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantCompositeContinuedINTEL, false, false, IR(766, 1), IR(53486, 36), IR(0, 0), IR(332, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpCompositeConstructContinuedINTEL, false, false, IR(766, 1), IR(53522, 33), IR(0, 0), IR(332, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpConvertFToBF16INTEL, true, true, IR(160, 3), IR(53555, 20), IR(0, 0), IR(333, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertBF16ToFINTEL, true, true, IR(160, 3), IR(53575, 20), IR(0, 0), IR(333, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpControlBarrierArriveEXT, false, false, IR(221, 3), IR(53595, 24), IR(245, 1), IR(334, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpControlBarrierWaitEXT, false, false, IR(221, 3), IR(53645, 22), IR(246, 1), IR(334, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpArithmeticFenceEXT, true, true, IR(160, 3), IR(16520, 19), IR(0, 0), IR(335, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpTaskSequenceCreateALTERA, true, true, IR(767, 7), IR(53691, 25), IR(247, 1), IR(336, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTaskSequenceAsyncALTERA, false, false, IR(168, 2), IR(53740, 24), IR(248, 1), IR(336, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTaskSequenceGetALTERA, true, true, IR(160, 3), IR(53787, 22), IR(249, 1), IR(336, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTaskSequenceReleaseALTERA, false, false, IR(10, 1), IR(53830, 26), IR(250, 1), IR(336, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeTaskSequenceALTERA, true, false, IR(68, 1), IR(53881, 23), IR(251, 1), IR(336, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupBitcastShuffleINTEL, true, true, IR(160, 3), IR(16886, 28), IR(0, 0), IR(337, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpStochasticRoundFToFINTEL, true, true, IR(774, 5), IR(53926, 25), IR(0, 0), IR(338, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpClampStochasticRoundFToSINTEL, true, true, IR(774, 5), IR(53951, 30), IR(0, 0), IR(339, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpSubgroupBlockPrefetchINTEL, false, false, IR(139, 3), IR(53981, 27), IR(0, 0), IR(340, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroup2DBlockLoadINTEL, false, false, IR(779, 10), IR(54008, 25), IR(0, 0), IR(116, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroup2DBlockLoadTransformINTEL, false, false, IR(779, 10), IR(54033, 34), IR(0, 0), IR(341, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroup2DBlockLoadTransposeINTEL, false, false, IR(779, 10), IR(54067, 34), IR(0, 0), IR(342, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroup2DBlockPrefetchINTEL, false, false, IR(789, 9), IR(54101, 29), IR(0, 0), IR(116, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroup2DBlockStoreINTEL, false, false, IR(779, 10), IR(54130, 26), IR(0, 0), IR(116, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupMatrixMultiplyAccumulateINTEL, true, true, IR(798, 7), IR(17171, 38), IR(0, 0), IR(343, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpBitwiseFunctionINTEL, true, true, IR(215, 6), IR(54218, 21), IR(0, 0), IR(344, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpUntypedVariableLengthArrayINTEL, true, true, IR(172, 4), IR(17237, 32), IR(0, 0), IR(345, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpConditionalExtensionINTEL, false, false, IR(45, 2), IR(54239, 26), IR(0, 0), IR(119, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kExtension},
  {spv::Op::OpConditionalEntryPointINTEL, false, false, IR(805, 5), IR(54265, 27), IR(0, 0), IR(119, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpConditionalCapabilityINTEL, false, false, IR(810, 2), IR(54292, 27), IR(0, 0), IR(119, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpSpecConstantTargetINTEL, true, true, IR(812, 4), IR(54319, 24), IR(0, 0), IR(346, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantArchitectureINTEL, true, true, IR(816, 6), IR(54343, 30), IR(0, 0), IR(346, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantCapabilitiesINTEL, true, true, IR(822, 3), IR(54410, 30), IR(0, 0), IR(346, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConditionalCopyObjectINTEL, true, true, IR(107, 3), IR(54440, 27), IR(0, 0), IR(119, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpPredicatedLoadINTEL, true, true, IR(648, 6), IR(54467, 20), IR(0, 0), IR(347, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpPredicatedStoreINTEL, false, false, IR(601, 4), IR(54487, 21), IR(0, 0), IR(347, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpPauseINTEL, false, false, IR(10, 1), IR(17481, 11), IR(0, 0), IR(348, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpGroupIMulKHR, true, true, IR(283, 5), IR(54508, 13), IR(0, 0), IR(349, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFMulKHR, true, true, IR(283, 5), IR(54521, 13), IR(0, 0), IR(349, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupBitwiseAndKHR, true, true, IR(283, 5), IR(54534, 19), IR(0, 0), IR(349, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupBitwiseOrKHR, true, true, IR(283, 5), IR(54553, 18), IR(0, 0), IR(349, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupBitwiseXorKHR, true, true, IR(283, 5), IR(54571, 19), IR(0, 0), IR(349, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupLogicalAndKHR, true, true, IR(283, 5), IR(54590, 19), IR(0, 0), IR(349, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupLogicalOrKHR, true, true, IR(283, 5), IR(54609, 18), IR(0, 0), IR(349, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupLogicalXorKHR, true, true, IR(283, 5), IR(54627, 19), IR(0, 0), IR(349, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpClampConvertFToSINTEL, true, true, IR(160, 3), IR(54646, 22), IR(0, 0), IR(339, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpRoundFToTF32INTEL, true, true, IR(160, 3), IR(54668, 18), IR(0, 0), IR(350, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpMaskedGatherINTEL, true, true, IR(825, 6), IR(54686, 18), IR(0, 0), IR(351, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpMaskedScatterINTEL, false, false, IR(831, 4), IR(54704, 19), IR(0, 0), IR(351, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpConvertHandleToImageINTEL, true, true, IR(160, 3), IR(54723, 26), IR(0, 0), IR(352, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpConvertHandleToSamplerINTEL, true, true, IR(160, 3), IR(54749, 28), IR(0, 0), IR(352, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpConvertHandleToSampledImageINTEL, true, true, IR(160, 3), IR(54777, 33), IR(0, 0), IR(352, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpFDot2MixAcc32VALVE, true, true, IR(130, 5), IR(54810, 19), IR(0, 0), IR(353, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFDot2MixAcc16VALVE, true, true, IR(130, 5), IR(54829, 19), IR(0, 0), IR(355, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFDot4MixAcc32VALVE, true, true, IR(130, 5), IR(54848, 19), IR(0, 0), IR(357, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
}};

// Opcode strings (without the 'Op' prefix) and opcode values, ordered by name.
// The fields in order are:
//   name, either the primary name or an alias, indexing into kStrings
//   index into kInstructionDesc
static const std::array<NameIndex, 957> kInstructionNames{{
  {IR(12230, 9), 443}, // 0 AbortKHR
  {IR(45045, 13), 621}, // 1 AbsISubINTEL
  {IR(45058, 13), 622}, // 2 AbsUSubINTEL
  {IR(32910, 12), 58}, // 3 AccessChain
  {IR(52113, 21), 807}, // 4 AliasDomainDeclINTEL
  {IR(52134, 20), 808}, // 5 AliasScopeDeclINTEL
  {IR(52154, 24), 809}, // 6 AliasScopeListDeclINTEL
  {IR(34207, 4), 143}, // 7 All
  {IR(39673, 25), 431}, // 8 AllocateNodePayloadsAMDX
  {IR(34203, 4), 142}, // 9 Any
  {IR(51900, 24), 798}, // 10 ArbitraryFloatACosINTEL
  {IR(51924, 26), 799}, // 11 ArbitraryFloatACosPiINTEL
  {IR(51850, 24), 796}, // 12 ArbitraryFloatASinINTEL
  {IR(51874, 26), 797}, // 13 ArbitraryFloatASinPiINTEL
  {IR(52000, 25), 802}, // 14 ArbitraryFloatATan2INTEL
  {IR(51950, 24), 800}, // 15 ArbitraryFloatATanINTEL
  {IR(51974, 26), 801}, // 16 ArbitraryFloatATanPiINTEL
  {IR(50870, 24), 769}, // 17 ArbitraryFloatAddALTERA
  {IR(50894, 23), 769}, // 18 ArbitraryFloatAddINTEL
  {IR(50699, 25), 766}, // 19 ArbitraryFloatCastALTERA
  {IR(50748, 32), 767}, // 20 ArbitraryFloatCastFromIntALTERA
  {IR(50780, 31), 767}, // 21 ArbitraryFloatCastFromIntINTEL
  {IR(50724, 24), 766}, // 22 ArbitraryFloatCastINTEL
  {IR(50811, 30), 768}, // 23 ArbitraryFloatCastToIntALTERA
  {IR(50841, 29), 768}, // 24 ArbitraryFloatCastToIntINTEL
  {IR(51385, 25), 780}, // 25 ArbitraryFloatCbrtALTERA
  {IR(51410, 24), 780}, // 26 ArbitraryFloatCbrtINTEL
  {IR(51751, 23), 792}, // 27 ArbitraryFloatCosINTEL
  {IR(51825, 25), 795}, // 28 ArbitraryFloatCosPiINTEL
  {IR(51011, 24), 772}, // 29 ArbitraryFloatDivALTERA
  {IR(51035, 23), 772}, // 30 ArbitraryFloatDivINTEL
  {IR(51238, 23), 777}, // 31 ArbitraryFloatEQALTERA
  {IR(51261, 22), 777}, // 32 ArbitraryFloatEQINTEL
  {IR(51678, 25), 789}, // 33 ArbitraryFloatExp10INTEL
  {IR(51654, 24), 788}, // 34 ArbitraryFloatExp2INTEL
  {IR(51631, 23), 787}, // 35 ArbitraryFloatExpINTEL
  {IR(51703, 25), 790}, // 36 ArbitraryFloatExpm1INTEL
  {IR(51103, 23), 774}, // 37 ArbitraryFloatGEALTERA
  {IR(51126, 22), 774}, // 38 ArbitraryFloatGEINTEL
  {IR(51058, 23), 773}, // 39 ArbitraryFloatGTALTERA
  {IR(51081, 22), 773}, // 40 ArbitraryFloatGTINTEL
  {IR(51434, 26), 781}, // 41 ArbitraryFloatHypotALTERA
  {IR(51460, 25), 781}, // 42 ArbitraryFloatHypotINTEL
  {IR(51193, 23), 776}, // 43 ArbitraryFloatLEALTERA
  {IR(51216, 22), 776}, // 44 ArbitraryFloatLEINTEL
  {IR(51148, 23), 775}, // 45 ArbitraryFloatLTALTERA
  {IR(51171, 22), 775}, // 46 ArbitraryFloatLTINTEL
  {IR(51581, 25), 785}, // 47 ArbitraryFloatLog10INTEL
  {IR(51606, 25), 786}, // 48 ArbitraryFloatLog1pINTEL
  {IR(51557, 24), 784}, // 49 ArbitraryFloatLog2INTEL
  {IR(51534, 23), 783}, // 50 ArbitraryFloatLogINTEL
  {IR(50964, 24), 771}, // 51 ArbitraryFloatMulALTERA
  {IR(50988, 23), 771}, // 52 ArbitraryFloatMulINTEL
  {IR(52025, 23), 803}, // 53 ArbitraryFloatPowINTEL
  {IR(52072, 24), 805}, // 54 ArbitraryFloatPowNINTEL
  {IR(52048, 24), 804}, // 55 ArbitraryFloatPowRINTEL
  {IR(51334, 26), 779}, // 56 ArbitraryFloatRSqrtALTERA
  {IR(51360, 25), 779}, // 57 ArbitraryFloatRSqrtINTEL
  {IR(51283, 26), 778}, // 58 ArbitraryFloatRecipALTERA
  {IR(51309, 25), 778}, // 59 ArbitraryFloatRecipINTEL
  {IR(51774, 26), 793}, // 60 ArbitraryFloatSinCosINTEL
  {IR(50642, 29), 765}, // 61 ArbitraryFloatSinCosPiALTERA
  {IR(50671, 28), 765}, // 62 ArbitraryFloatSinCosPiINTEL
  {IR(51728, 23), 791}, // 63 ArbitraryFloatSinINTEL
  {IR(51800, 25), 794}, // 64 ArbitraryFloatSinPiINTEL
  {IR(51485, 25), 782}, // 65 ArbitraryFloatSqrtALTERA
  {IR(51510, 24), 782}, // 66 ArbitraryFloatSqrtINTEL
  {IR(50917, 24), 770}, // 67 ArbitraryFloatSubALTERA
  {IR(50941, 23), 770}, // 68 ArbitraryFloatSubINTEL
  {IR(16520, 19), 853}, // 69 ArithmeticFenceEXT
  {IR(32957, 12), 61}, // 70 ArrayLength
  {IR(45292, 13), 637}, // 71 AsmCallINTEL
  {IR(14813, 9), 636}, // 72 AsmINTEL
  {IR(45277, 15), 635}, // 73 AsmTargetINTEL
  {IR(45333, 14), 640}, // 74 AssumeTrueKHR
  {IR(35229, 10), 220}, // 75 AtomicAnd
  {IR(35081, 22), 210}, // 76 AtomicCompareExchange
  {IR(35103, 26), 211}, // 77 AtomicCompareExchangeWeak
  {IR(35066, 15), 209}, // 78 AtomicExchange
  {IR(53392, 14), 843}, // 79 AtomicFAddEXT
  {IR(45319, 14), 639}, // 80 AtomicFMaxEXT
  {IR(45305, 14), 638}, // 81 AtomicFMinEXT
  {IR(36614, 16), 292}, // 82 AtomicFlagClear
  {IR(36593, 21), 291}, // 83 AtomicFlagTestAndSet
  {IR(35163, 11), 214}, // 84 AtomicIAdd
  {IR(35146, 17), 213}, // 85 AtomicIDecrement
  {IR(35129, 17), 212}, // 86 AtomicIIncrement
  {IR(35174, 11), 215}, // 87 AtomicISub
  {IR(35043, 11), 207}, // 88 AtomicLoad
  {IR(35239, 9), 221}, // 89 AtomicOr
  {IR(35207, 11), 218}, // 90 AtomicSMax
  {IR(35185, 11), 216}, // 91 AtomicSMin
  {IR(35054, 12), 208}, // 92 AtomicStore
  {IR(35218, 11), 219}, // 93 AtomicUMax
  {IR(35196, 11), 217}, // 94 AtomicUMin
  {IR(35248, 10), 222}, // 95 AtomicXor
  {IR(11867, 19), 413}, // 96 BFloat16MulAddQCOM
  {IR(43286, 28), 561}, // 97 BeginInvocationInterlockEXT
  {IR(39140, 17), 408}, // 98 BitCastArrayQCOM
  {IR(34827, 9), 191}, // 99 BitCount
  {IR(34767, 15), 187}, // 100 BitFieldInsert
  {IR(34782, 17), 188}, // 101 BitFieldSExtract
  {IR(34799, 17), 189}, // 102 BitFieldUExtract
  {IR(34816, 11), 190}, // 103 BitReverse
  {IR(33955, 8), 114}, // 104 Bitcast
  {IR(11094, 18), 358}, // 105 BitcastExtractEXT
  {IR(34752, 11), 185}, // 106 BitwiseAnd
  {IR(54218, 21), 869}, // 107 BitwiseFunctionINTEL
  {IR(34731, 10), 183}, // 108 BitwiseOr
  {IR(34741, 11), 184}, // 109 BitwiseXor
  {IR(35358, 7), 227}, // 110 Branch
  {IR(35365, 18), 228}, // 111 BranchConditional
  {IR(39934, 17), 442}, // 112 BufferPointerEXT
  {IR(36226, 13), 277}, // 113 BuildNDRange
  {IR(31971, 11), 15}, // 114 Capability
  {IR(36184, 26), 275}, // 115 CaptureEventProfilingInfo
  {IR(54646, 22), 889}, // 116 ClampConvertFToSINTEL
  {IR(53951, 30), 861}, // 117 ClampStochasticRoundFToSINTEL
  {IR(37690, 23), 344}, // 118 ColorAttachmentReadEXT
  {IR(35776, 15), 255}, // 119 CommitReadPipe
  {IR(35791, 16), 256}, // 120 CommitWritePipe
  {IR(33217, 19), 72}, // 121 CompositeConstruct
  {IR(53522, 33), 848}, // 122 CompositeConstructContinuedINTEL
  {IR(39344, 30), 416}, // 123 CompositeConstructCoopMatQCOM
  {IR(38848, 31), 396}, // 124 CompositeConstructReplicateEXT
  {IR(33236, 17), 73}, // 125 CompositeExtract
  {IR(39374, 28), 417}, // 126 CompositeExtractCoopMatQCOM
  {IR(33253, 16), 74}, // 127 CompositeInsert
  {IR(54292, 27), 873}, // 128 ConditionalCapabilityINTEL
  {IR(54440, 27), 877}, // 129 ConditionalCopyObjectINTEL
  {IR(54265, 27), 872}, // 130 ConditionalEntryPointINTEL
  {IR(54239, 26), 871}, // 131 ConditionalExtensionINTEL
  {IR(19444, 9), 39}, // 132 Constant
  {IR(32477, 18), 40}, // 133 ConstantComposite
  {IR(53454, 32), 846}, // 134 ConstantCompositeContinuedINTEL
  {IR(38784, 30), 394}, // 135 ConstantCompositeReplicateEXT
  {IR(12239, 16), 447}, // 136 ConstantDataKHR
  {IR(32425, 14), 38}, // 137 ConstantFalse
  {IR(45223, 29), 633}, // 138 ConstantFunctionPointerINTEL
  {IR(32589, 13), 42}, // 139 ConstantNull
  {IR(36669, 20), 296}, // 140 ConstantPipeStorage
  {IR(32573, 16), 41}, // 141 ConstantSampler
  {IR(39999, 18), 446}, // 142 ConstantSizeOfEXT
  {IR(39826, 19), 437}, // 143 ConstantStringAMDX
  {IR(32412, 13), 37}, // 144 ConstantTrue
  {IR(35014, 15), 205}, // 145 ControlBarrier
  {IR(53595, 24), 851}, // 146 ControlBarrierArriveEXT
  {IR(53619, 26), 851}, // 147 ControlBarrierArriveINTEL
  {IR(53645, 22), 852}, // 148 ControlBarrierWaitEXT
  {IR(53667, 24), 852}, // 149 ControlBarrierWaitINTEL
  {IR(53575, 20), 850}, // 150 ConvertBF16ToFINTEL
  {IR(53555, 20), 849}, // 151 ConvertFToBF16INTEL
  {IR(33761, 12), 100}, // 152 ConvertFToS
  {IR(33749, 12), 99}, // 153 ConvertFToU
  {IR(54723, 26), 893}, // 154 ConvertHandleToImageINTEL
  {IR(54777, 33), 895}, // 155 ConvertHandleToSampledImageINTEL
  {IR(54749, 28), 894}, // 156 ConvertHandleToSamplerINTEL
  {IR(44026, 18), 585}, // 157 ConvertImageToUNV
  {IR(33838, 14), 107}, // 158 ConvertPtrToU
  {IR(33773, 12), 101}, // 159 ConvertSToF
  {IR(44089, 25), 588}, // 160 ConvertSampledImageToUNV
  {IR(44044, 20), 586}, // 161 ConvertSamplerToUNV
  {IR(38362, 35), 380}, // 162 ConvertUToAccelerationStructureKHR
  {IR(33785, 12), 102}, // 163 ConvertUToF
  {IR(43988, 18), 583}, // 164 ConvertUToImageNV
  {IR(33882, 14), 110}, // 165 ConvertUToPtr
  {IR(44064, 25), 587}, // 166 ConvertUToSampledImageNV
  {IR(44006, 20), 584}, // 167 ConvertUToSamplerNV
  {IR(41521, 27), 499}, // 168 CooperativeMatrixConvertNV
  {IR(41490, 31), 499}, // 169 CooperativeMatrixConvertUseEXT
  {IR(14460, 34), 560}, // 170 CooperativeMatrixGetCoordinateEXT
  {IR(38757, 27), 393}, // 171 CooperativeMatrixLengthKHR
  {IR(43260, 26), 559}, // 172 CooperativeMatrixLengthNV
  {IR(38625, 25), 390}, // 173 CooperativeMatrixLoadKHR
  {IR(43185, 24), 556}, // 174 CooperativeMatrixLoadNV
  {IR(43511, 30), 564}, // 175 CooperativeMatrixLoadTensorNV
  {IR(38730, 27), 392}, // 176 CooperativeMatrixMulAddKHR
  {IR(43234, 26), 558}, // 177 CooperativeMatrixMulAddNV
  {IR(43572, 33), 566}, // 178 CooperativeMatrixPerElementOpEXT
  {IR(43605, 32), 566}, // 179 CooperativeMatrixPerElementOpNV
  {IR(43383, 27), 563}, // 180 CooperativeMatrixReduceEXT
  {IR(43410, 26), 563}, // 181 CooperativeMatrixReduceNV
  {IR(38650, 26), 391}, // 182 CooperativeMatrixStoreKHR
  {IR(43209, 25), 557}, // 183 CooperativeMatrixStoreNV
  {IR(43541, 31), 565}, // 184 CooperativeMatrixStoreTensorNV
  {IR(43959, 29), 582}, // 185 CooperativeMatrixTransposeNV
  {IR(41744, 24), 506}, // 186 CooperativeVectorLoadNV
  {IR(44716, 37), 608}, // 187 CooperativeVectorMatrixAccumulateEXT
  {IR(44589, 31), 604}, // 188 CooperativeVectorMatrixLoadEXT
  {IR(44650, 33), 606}, // 189 CooperativeVectorMatrixMulAddEXT
  {IR(41458, 32), 498}, // 190 CooperativeVectorMatrixMulAddNV
  {IR(44620, 30), 605}, // 191 CooperativeVectorMatrixMulEXT
  {IR(41348, 29), 495}, // 192 CooperativeVectorMatrixMulNV
  {IR(41377, 42), 496}, // 193 CooperativeVectorOuterProductAccumulateNV
  {IR(44683, 33), 607}, // 194 CooperativeVectorOuterProductEXT
  {IR(41419, 39), 497}, // 195 CooperativeVectorReduceSumAccumulateNV
  {IR(41768, 25), 507}, // 196 CooperativeVectorStoreNV
  {IR(37649, 12), 340}, // 197 CopyLogical
  {IR(32883, 11), 56}, // 198 CopyMemory
  {IR(32894, 16), 57}, // 199 CopyMemorySized
  {IR(33269, 11), 75}, // 200 CopyObject
  {IR(36689, 26), 297}, // 201 CreatePipeFromPipeStorage
  {IR(43673, 21), 569}, // 202 CreateTensorLayoutNV
  {IR(43793, 19), 574}, // 203 CreateTensorViewNV
  {IR(36136, 16), 272}, // 204 CreateUserEvent
  {IR(52590, 30), 822}, // 205 CrossWorkgroupCastToPtrALTERA
  {IR(52620, 29), 822}, // 206 CrossWorkgroupCastToPtrINTEL
  {IR(34836, 5), 192}, // 207 DPdx
  {IR(34882, 11), 198}, // 208 DPdxCoarse
  {IR(34853, 9), 195}, // 209 DPdxFine
  {IR(34841, 5), 193}, // 210 DPdy
  {IR(34893, 11), 199}, // 211 DPdyCoarse
  {IR(34862, 9), 196}, // 212 DPdyFine
  {IR(33043, 9), 64}, // 213 Decorate
  {IR(36866, 11), 305}, // 214 DecorateId
  {IR(45357, 15), 642}, // 215 DecorateString
  {IR(45372, 21), 642}, // 216 DecorateStringGOOGLE
  {IR(33067, 16), 66}, // 217 DecorationGroup
  {IR(13814, 25), 577}, // 218 DemoteToHelperInvocation
  {IR(13839, 28), 577}, // 219 DemoteToHelperInvocationEXT
  {IR(37713, 23), 345}, // 220 DepthAttachmentReadEXT
  {IR(34152, 4), 137}, // 221 Dot
  {IR(41548, 17), 500}, // 222 EmitMeshTasksEXT
  {IR(34941, 17), 203}, // 223 EmitStreamVertex
  {IR(34917, 11), 201}, // 224 EmitVertex
  {IR(43314, 26), 562}, // 225 EndInvocationInterlockEXT
  {IR(34928, 13), 202}, // 226 EndPrimitive
  {IR(34958, 19), 204}, // 227 EndStreamPrimitive
  {IR(35972, 14), 265}, // 228 EnqueueKernel
  {IR(35958, 14), 264}, // 229 EnqueueMarker
  {IR(39698, 24), 432}, // 230 EnqueueNodePayloadsAMDX
  {IR(31886, 11), 13}, // 231 EntryPoint
  {IR(38343, 19), 379}, // 232 ExecuteCallableKHR
  {IR(42896, 18), 546}, // 233 ExecuteCallableNV
  {IR(31929, 14), 14}, // 234 ExecutionMode
  {IR(36850, 16), 304}, // 235 ExecutionModeId
  {IR(45347, 10), 641}, // 236 ExpectKHR
  {IR(31740, 8), 11}, // 237 ExtInst
  {IR(31680, 14), 10}, // 238 ExtInstImport
  {IR(38280, 26), 376}, // 239 ExtInstWithForwardRefsKHR
  {IR(31670, 10), 9}, // 240 Extension
  {IR(39402, 20), 418}, // 241 ExtractSubArrayQCOM
  {IR(33984, 5), 118}, // 242 FAdd
  {IR(33815, 9), 105}, // 243 FConvert
  {IR(34019, 5), 125}, // 244 FDiv
  {IR(54829, 19), 897}, // 245 FDot2MixAcc16VALVE
  {IR(54810, 19), 896}, // 246 FDot2MixAcc32VALVE
  {IR(54848, 19), 898}, // 247 FDot4MixAcc32VALVE
  {IR(34044, 5), 130}, // 248 FMod
  {IR(34004, 5), 122}, // 249 FMul
  {IR(33971, 8), 116}, // 250 FNegate
  {IR(34481, 10), 168}, // 251 FOrdEqual
  {IR(34559, 16), 174}, // 252 FOrdGreaterThan
  {IR(34631, 21), 178}, // 253 FOrdGreaterThanEqual
  {IR(34531, 13), 172}, // 254 FOrdLessThan
  {IR(34593, 18), 176}, // 255 FOrdLessThanEqual
  {IR(34503, 13), 170}, // 256 FOrdNotEqual
  {IR(16009, 14), 825}, // 257 FPGARegALTERA
  {IR(16023, 13), 825}, // 258 FPGARegINTEL
  {IR(34039, 5), 129}, // 259 FRem
  {IR(33994, 5), 120}, // 260 FSub
  {IR(34491, 12), 169}, // 261 FUnordEqual
  {IR(34575, 18), 175}, // 262 FUnordGreaterThan
  {IR(34652, 23), 179}, // 263 FUnordGreaterThanEqual
  {IR(34544, 15), 173}, // 264 FUnordLessThan
  {IR(34611, 20), 177}, // 265 FUnordLessThanEqual
  {IR(34516, 15), 171}, // 266 FUnordNotEqual
  {IR(41706, 38), 505}, // 267 FetchMicroTriangleVertexBarycentricNV
  {IR(41671, 35), 504}, // 268 FetchMicroTriangleVertexPositionNV
  {IR(39747, 29), 434}, // 269 FinishWritingNodePayloadAMDX
  {IR(52304, 15), 814}, // 270 FixedCosALTERA
  {IR(52319, 14), 814}, // 271 FixedCosINTEL
  {IR(52401, 17), 817}, // 272 FixedCosPiALTERA
  {IR(52418, 16), 817}, // 273 FixedCosPiINTEL
  {IR(52502, 15), 820}, // 274 FixedExpALTERA
  {IR(52517, 14), 820}, // 275 FixedExpINTEL
  {IR(52473, 15), 819}, // 276 FixedLogALTERA
  {IR(52488, 14), 819}, // 277 FixedLogINTEL
  {IR(52209, 17), 811}, // 278 FixedRecipALTERA
  {IR(52226, 16), 811}, // 279 FixedRecipINTEL
  {IR(52242, 17), 812}, // 280 FixedRsqrtALTERA
  {IR(52259, 16), 812}, // 281 FixedRsqrtINTEL
  {IR(52275, 15), 813}, // 282 FixedSinALTERA
  {IR(52333, 18), 815}, // 283 FixedSinCosALTERA
  {IR(52351, 17), 815}, // 284 FixedSinCosINTEL
  {IR(52434, 20), 818}, // 285 FixedSinCosPiALTERA
  {IR(52454, 19), 818}, // 286 FixedSinCosPiINTEL
  {IR(52290, 14), 813}, // 287 FixedSinINTEL
  {IR(52368, 17), 816}, // 288 FixedSinPiALTERA
  {IR(52385, 16), 816}, // 289 FixedSinPiINTEL
  {IR(52178, 16), 810}, // 290 FixedSqrtALTERA
  {IR(52194, 15), 810}, // 291 FixedSqrtINTEL
  {IR(38197, 7), 370}, // 292 FmaKHR
  {IR(39643, 17), 429}, // 293 FragmentFetchAMD
  {IR(39622, 21), 428}, // 294 FragmentMaskFetchAMD
  {IR(40047, 10), 450}, // 295 FreezeKHR
  {IR(30719, 9), 48}, // 296 Function
  {IR(32792, 13), 51}, // 297 FunctionCall
  {IR(32780, 12), 50}, // 298 FunctionEnd
  {IR(32762, 18), 49}, // 299 FunctionParameter
  {IR(45252, 25), 634}, // 300 FunctionPointerCallINTEL
  {IR(34846, 7), 194}, // 301 Fwidth
  {IR(34904, 13), 200}, // 302 FwidthCoarse
  {IR(34871, 11), 197}, // 303 FwidthFine
  {IR(33913, 17), 112}, // 304 GenericCastToPtr
  {IR(33930, 25), 113}, // 305 GenericCastToPtrExplicit
  {IR(32969, 23), 62}, // 306 GenericPtrMemSemantics
  {IR(36210, 16), 276}, // 307 GetDefaultQueue
  {IR(40057, 34), 451}, // 308 GetInstanceCustomIndexAtLevelAMDX
  {IR(40091, 25), 452}, // 309 GetInstanceIdAtLevelAMDX
  {IR(36715, 35), 298}, // 310 GetKernelLocalSizeForSubgroupCount
  {IR(36750, 25), 299}, // 311 GetKernelMaxNumSubgroups
  {IR(36016, 32), 267}, // 312 GetKernelNDrangeMaxSubGroupSize
  {IR(35986, 30), 266}, // 313 GetKernelNDrangeSubGroupCount
  {IR(36071, 40), 269}, // 314 GetKernelPreferredWorkGroupSizeMultiple
  {IR(36048, 23), 268}, // 315 GetKernelWorkGroupSize
  {IR(35842, 18), 259}, // 316 GetMaxPipePackets
  {IR(35824, 18), 258}, // 317 GetNumPipePackets
  {IR(40116, 28), 453}, // 318 GetObjectToWorldAtLevelAMDX
  {IR(40144, 28), 454}, // 319 GetWorldToObjectAtLevelAMDX
  {IR(10947, 9), 353}, // 320 GraphARM
  {IR(37865, 17), 351}, // 321 GraphConstantARM
  {IR(37933, 12), 356}, // 322 GraphEndARM
  {IR(37882, 19), 352}, // 323 GraphEntryPointARM
  {IR(37901, 14), 354}, // 324 GraphInputARM
  {IR(37915, 18), 355}, // 325 GraphSetOutputARM
  {IR(35529, 9), 238}, // 326 GroupAll
  {IR(35538, 9), 239}, // 327 GroupAny
  {IR(35498, 15), 236}, // 328 GroupAsyncCopy
  {IR(54534, 19), 883}, // 329 GroupBitwiseAndKHR
  {IR(54553, 18), 884}, // 330 GroupBitwiseOrKHR
  {IR(54571, 19), 885}, // 331 GroupBitwiseXorKHR
  {IR(35547, 15), 240}, // 332 GroupBroadcast
  {IR(35917, 20), 262}, // 333 GroupCommitReadPipe
  {IR(35937, 21), 263}, // 334 GroupCommitWritePipe
  {IR(33083, 14), 67}, // 335 GroupDecorate
  {IR(35605, 10), 242}, // 336 GroupFAdd
  {IR(39461, 23), 421}, // 337 GroupFAddNonUniformAMD
  {IR(35645, 10), 246}, // 338 GroupFMax
  {IR(39553, 23), 425}, // 339 GroupFMaxNonUniformAMD
  {IR(35615, 10), 243}, // 340 GroupFMin
  {IR(39484, 23), 422}, // 341 GroupFMinNonUniformAMD
  {IR(54521, 13), 882}, // 342 GroupFMulKHR
  {IR(35595, 10), 241}, // 343 GroupIAdd
  {IR(39438, 23), 420}, // 344 GroupIAddNonUniformAMD
  {IR(54508, 13), 881}, // 345 GroupIMulKHR
  {IR(54590, 19), 886}, // 346 GroupLogicalAndKHR
  {IR(54609, 18), 887}, // 347 GroupLogicalOrKHR
  {IR(54627, 19), 888}, // 348 GroupLogicalXorKHR
  {IR(33142, 20), 68}, // 349 GroupMemberDecorate
  {IR(36898, 19), 307}, // 350 GroupNonUniformAll
  {IR(36936, 24), 309}, // 351 GroupNonUniformAllEqual
  {IR(36917, 19), 308}, // 352 GroupNonUniformAny
  {IR(7374, 22), 312}, // 353 GroupNonUniformBallot
  {IR(37076, 30), 315}, // 354 GroupNonUniformBallotBitCount
  {IR(37044, 32), 314}, // 355 GroupNonUniformBallotBitExtract
  {IR(37106, 29), 316}, // 356 GroupNonUniformBallotFindLSB
  {IR(37135, 29), 317}, // 357 GroupNonUniformBallotFindMSB
  {IR(37442, 26), 332}, // 358 GroupNonUniformBitwiseAnd
  {IR(37468, 25), 333}, // 359 GroupNonUniformBitwiseOr
  {IR(37493, 26), 334}, // 360 GroupNonUniformBitwiseXor
  {IR(36960, 25), 310}, // 361 GroupNonUniformBroadcast
  {IR(36985, 30), 311}, // 362 GroupNonUniformBroadcastFirst
  {IR(36877, 21), 306}, // 363 GroupNonUniformElect
  {IR(37262, 20), 323}, // 364 GroupNonUniformFAdd
  {IR(37422, 20), 331}, // 365 GroupNonUniformFMax
  {IR(37362, 20), 328}, // 366 GroupNonUniformFMin
  {IR(37302, 20), 325}, // 367 GroupNonUniformFMul
  {IR(37242, 20), 322}, // 368 GroupNonUniformIAdd
  {IR(37282, 20), 324}, // 369 GroupNonUniformIMul
  {IR(37015, 29), 313}, // 370 GroupNonUniformInverseBallot
  {IR(37519, 26), 335}, // 371 GroupNonUniformLogicalAnd
  {IR(37545, 25), 336}, // 372 GroupNonUniformLogicalOr
  {IR(37570, 26), 337}, // 373 GroupNonUniformLogicalXor
  {IR(41583, 28), 502}, // 374 GroupNonUniformPartitionEXT
  {IR(41611, 27), 502}, // 375 GroupNonUniformPartitionNV
  {IR(39868, 26), 439}, // 376 GroupNonUniformQuadAllKHR
  {IR(39894, 26), 440}, // 377 GroupNonUniformQuadAnyKHR
  {IR(37596, 29), 338}, // 378 GroupNonUniformQuadBroadcast
  {IR(37625, 24), 339}, // 379 GroupNonUniformQuadSwap
  {IR(16248, 25), 374}, // 380 GroupNonUniformRotateKHR
  {IR(37382, 20), 329}, // 381 GroupNonUniformSMax
  {IR(37322, 20), 326}, // 382 GroupNonUniformSMin
  {IR(10656, 23), 318}, // 383 GroupNonUniformShuffle
  {IR(37215, 27), 321}, // 384 GroupNonUniformShuffleDown
  {IR(37190, 25), 320}, // 385 GroupNonUniformShuffleUp
  {IR(37164, 26), 319}, // 386 GroupNonUniformShuffleXor
  {IR(37402, 20), 330}, // 387 GroupNonUniformUMax
  {IR(37342, 20), 327}, // 388 GroupNonUniformUMin
  {IR(35860, 28), 260}, // 389 GroupReserveReadPipePackets
  {IR(35888, 29), 261}, // 390 GroupReserveWritePipePackets
  {IR(35665, 10), 248}, // 391 GroupSMax
  {IR(39599, 23), 427}, // 392 GroupSMaxNonUniformAMD
  {IR(35635, 10), 245}, // 393 GroupSMin
  {IR(39530, 23), 424}, // 394 GroupSMinNonUniformAMD
  {IR(35655, 10), 247}, // 395 GroupUMax
  {IR(39576, 23), 426}, // 396 GroupUMaxNonUniformAMD
  {IR(35625, 10), 244}, // 397 GroupUMin
  {IR(39507, 23), 423}, // 398 GroupUMinNonUniformAMD
  {IR(35513, 16), 237}, // 399 GroupWaitEvents
  {IR(42240, 26), 523}, // 400 HitObjectExecuteShaderEXT
  {IR(40843, 25), 475}, // 401 HitObjectExecuteShaderNV
  {IR(42293, 26), 525}, // 402 HitObjectGetAttributesEXT
  {IR(40894, 25), 477}, // 403 HitObjectGetAttributesNV
  {IR(42972, 24), 548}, // 404 HitObjectGetClusterIdNV
  {IR(42266, 27), 524}, // 405 HitObjectGetCurrentTimeEXT
  {IR(40868, 26), 476}, // 406 HitObjectGetCurrentTimeNV
  {IR(42372, 29), 528}, // 407 HitObjectGetGeometryIndexEXT
  {IR(40970, 28), 480}, // 408 HitObjectGetGeometryIndexNV
  {IR(42319, 23), 526}, // 409 HitObjectGetHitKindEXT
  {IR(40919, 22), 478}, // 410 HitObjectGetHitKindNV
  {IR(42427, 35), 530}, // 411 HitObjectGetInstanceCustomIndexEXT
  {IR(41023, 34), 482}, // 412 HitObjectGetInstanceCustomIndexNV
  {IR(42401, 26), 529}, // 413 HitObjectGetInstanceIdEXT
  {IR(40998, 25), 481}, // 414 HitObjectGetInstanceIdNV
  {IR(41873, 51), 511}, // 415 HitObjectGetIntersectionTriangleVertexPositionsEXT
  {IR(44455, 27), 598}, // 416 HitObjectGetLSSPositionsNV
  {IR(44482, 23), 599}, // 417 HitObjectGetLSSRadiiNV
  {IR(42493, 34), 532}, // 418 HitObjectGetObjectRayDirectionEXT
  {IR(40555, 33), 465}, // 419 HitObjectGetObjectRayDirectionNV
  {IR(42462, 31), 531}, // 420 HitObjectGetObjectRayOriginEXT
  {IR(40588, 30), 466}, // 421 HitObjectGetObjectRayOriginNV
  {IR(42590, 29), 535}, // 422 HitObjectGetObjectToWorldEXT
  {IR(40527, 28), 464}, // 423 HitObjectGetObjectToWorldNV
  {IR(42342, 30), 527}, // 424 HitObjectGetPrimitiveIndexEXT
  {IR(40941, 29), 479}, // 425 HitObjectGetPrimitiveIndexNV
  {IR(41924, 24), 512}, // 426 HitObjectGetRayFlagsEXT
  {IR(42648, 23), 537}, // 427 HitObjectGetRayTMaxEXT
  {IR(41118, 22), 485}, // 428 HitObjectGetRayTMaxNV
  {IR(42996, 23), 549}, // 429 HitObjectGetRayTMinEXT
  {IR(41140, 22), 486}, // 430 HitObjectGetRayTMinNV
  {IR(43019, 45), 550}, // 431 HitObjectGetShaderBindingTableRecordIndexEXT
  {IR(40683, 44), 469}, // 432 HitObjectGetShaderBindingTableRecordIndexNV
  {IR(43064, 40), 551}, // 433 HitObjectGetShaderRecordBufferHandleEXT
  {IR(40644, 39), 468}, // 434 HitObjectGetShaderRecordBufferHandleNV
  {IR(44399, 29), 596}, // 435 HitObjectGetSpherePositionNV
  {IR(44428, 27), 597}, // 436 HitObjectGetSphereRadiusNV
  {IR(42527, 33), 533}, // 437 HitObjectGetWorldRayDirectionEXT
  {IR(41057, 32), 483}, // 438 HitObjectGetWorldRayDirectionNV
  {IR(42560, 30), 534}, // 439 HitObjectGetWorldRayOriginEXT
  {IR(41089, 29), 484}, // 440 HitObjectGetWorldRayOriginNV
  {IR(42619, 29), 536}, // 441 HitObjectGetWorldToObjectEXT
  {IR(40499, 28), 463}, // 442 HitObjectGetWorldToObjectNV
  {IR(43104, 20), 552}, // 443 HitObjectIsEmptyEXT
  {IR(41162, 19), 487}, // 444 HitObjectIsEmptyNV
  {IR(43124, 18), 553}, // 445 HitObjectIsHitEXT
  {IR(41181, 17), 488}, // 446 HitObjectIsHitNV
  {IR(44528, 20), 601}, // 447 HitObjectIsLSSHitNV
  {IR(43142, 19), 554}, // 448 HitObjectIsMissEXT
  {IR(41198, 18), 489}, // 449 HitObjectIsMissNV
  {IR(44505, 23), 600}, // 450 HitObjectIsSphereHitNV
  {IR(42216, 24), 522}, // 451 HitObjectRecordEmptyEXT
  {IR(40727, 23), 470}, // 452 HitObjectRecordEmptyNV
  {IR(41793, 28), 508}, // 453 HitObjectRecordFromQueryEXT
  {IR(40408, 27), 460}, // 454 HitObjectRecordHitMotionNV
  {IR(40770, 21), 472}, // 455 HitObjectRecordHitNV
  {IR(40435, 36), 461}, // 456 HitObjectRecordHitWithIndexMotionNV
  {IR(40791, 30), 473}, // 457 HitObjectRecordHitWithIndexNV
  {IR(41821, 23), 509}, // 458 HitObjectRecordMissEXT
  {IR(41844, 29), 510}, // 459 HitObjectRecordMissMotionEXT
  {IR(40471, 28), 462}, // 460 HitObjectRecordMissMotionNV
  {IR(40821, 22), 474}, // 461 HitObjectRecordMissNV
  {IR(41993, 33), 514}, // 462 HitObjectReorderExecuteShaderEXT
  {IR(41948, 45), 513}, // 463 HitObjectSetShaderBindingTableRecordIndexEXT
  {IR(42058, 38), 516}, // 464 HitObjectTraceMotionReorderExecuteEXT
  {IR(42168, 21), 520}, // 465 HitObjectTraceRayEXT
  {IR(42189, 27), 521}, // 466 HitObjectTraceRayMotionEXT
  {IR(40618, 26), 467}, // 467 HitObjectTraceRayMotionNV
  {IR(40750, 20), 471}, // 468 HitObjectTraceRayNV
  {IR(42026, 32), 515}, // 469 HitObjectTraceReorderExecuteEXT
  {IR(33979, 5), 117}, // 470 IAdd
  {IR(34156, 10), 138}, // 471 IAddCarry
  {IR(45071, 13), 623}, // 472 IAddSatINTEL
  {IR(45097, 14), 625}, // 473 IAverageINTEL
  {IR(45125, 21), 627}, // 474 IAverageRoundedINTEL
  {IR(34352, 7), 158}, // 475 IEqual
  {IR(33999, 5), 121}, // 476 IMul
  {IR(45193, 15), 631}, // 477 IMul32x16INTEL
  {IR(34359, 10), 159}, // 478 INotEqual
  {IR(33989, 5), 119}, // 479 ISub
  {IR(34166, 11), 139}, // 480 ISubBorrow
  {IR(45167, 13), 629}, // 481 ISubSatINTEL
  {IR(38397, 22), 381}, // 482 IgnoreIntersectionKHR
  {IR(42714, 21), 539}, // 483 IgnoreIntersectionNV
  {IR(30763, 6), 91}, // 484 Image
  {IR(39244, 29), 412}, // 485 ImageBlockMatchGatherSADQCOM
  {IR(39215, 29), 411}, // 486 ImageBlockMatchGatherSSDQCOM
  {IR(39117, 23), 407}, // 487 ImageBlockMatchSADQCOM
  {IR(39094, 23), 406}, // 488 ImageBlockMatchSSDQCOM
  {IR(39186, 29), 410}, // 489 ImageBlockMatchWindowSADQCOM
  {IR(39157, 29), 409}, // 490 ImageBlockMatchWindowSSDQCOM
  {IR(39075, 19), 405}, // 491 ImageBoxFilterQCOM
  {IR(33597, 16), 88}, // 492 ImageDrefGather
  {IR(33574, 11), 86}, // 493 ImageFetch
  {IR(33585, 12), 87}, // 494 ImageGather
  {IR(39422, 16), 419}, // 495 ImageGatherQCOM
  {IR(33634, 17), 92}, // 496 ImageQueryFormat
  {IR(33714, 17), 97}, // 497 ImageQueryLevels
  {IR(33700, 14), 96}, // 498 ImageQueryLod
  {IR(33651, 16), 93}, // 499 ImageQueryOrder
  {IR(33731, 18), 98}, // 500 ImageQuerySamples
  {IR(33685, 15), 95}, // 501 ImageQuerySize
  {IR(33667, 18), 94}, // 502 ImageQuerySizeLod
  {IR(33613, 10), 89}, // 503 ImageRead
  {IR(33431, 27), 81}, // 504 ImageSampleDrefExplicitLod
  {IR(33404, 27), 80}, // 505 ImageSampleDrefImplicitLod
  {IR(33381, 23), 79}, // 506 ImageSampleExplicitLod
  {IR(41285, 23), 493}, // 507 ImageSampleFootprintNV
  {IR(33335, 23), 78}, // 508 ImageSampleImplicitLod
  {IR(33543, 31), 85}, // 509 ImageSampleProjDrefExplicitLod
  {IR(33512, 31), 84}, // 510 ImageSampleProjDrefImplicitLod
  {IR(33485, 27), 83}, // 511 ImageSampleProjExplicitLod
  {IR(33458, 27), 82}, // 512 ImageSampleProjImplicitLod
  {IR(39051, 24), 404}, // 513 ImageSampleWeightedQCOM
  {IR(36538, 22), 288}, // 514 ImageSparseDrefGather
  {IR(36503, 17), 286}, // 515 ImageSparseFetch
  {IR(36520, 18), 287}, // 516 ImageSparseGather
  {IR(36630, 16), 293}, // 517 ImageSparseRead
  {IR(36330, 33), 281}, // 518 ImageSparseSampleDrefExplicitLod
  {IR(36297, 33), 280}, // 519 ImageSparseSampleDrefImplicitLod
  {IR(36268, 29), 279}, // 520 ImageSparseSampleExplicitLod
  {IR(36239, 29), 278}, // 521 ImageSparseSampleImplicitLod
  {IR(36466, 37), 285}, // 522 ImageSparseSampleProjDrefExplicitLod
  {IR(36429, 37), 284}, // 523 ImageSparseSampleProjDrefImplicitLod
  {IR(36396, 33), 283}, // 524 ImageSparseSampleProjExplicitLod
  {IR(36363, 33), 282}, // 525 ImageSparseSampleProjImplicitLod
  {IR(36560, 26), 289}, // 526 ImageSparseTexelsResident
  {IR(32814, 18), 53}, // 527 ImageTexelPointer
  {IR(39303, 20), 414}, // 528 ImageVectorReadQCOM
  {IR(39323, 21), 415}, // 529 ImageVectorWriteQCOM
  {IR(33623, 11), 90}, // 530 ImageWrite
  {IR(32922, 20), 59}, // 531 InBoundsAccessChain
  {IR(32992, 23), 63}, // 532 InBoundsPtrAccessChain
  {IR(34223, 9), 146}, // 533 IsFinite
  {IR(43859, 22), 578}, // 534 IsHelperInvocationEXT
  {IR(34217, 6), 145}, // 535 IsInf
  {IR(34211, 6), 144}, // 536 IsNan
  {IR(39803, 23), 436}, // 537 IsNodePayloadValidAMDX
  {IR(34232, 9), 147}, // 538 IsNormal
  {IR(36152, 13), 273}, // 539 IsValidEvent
  {IR(35807, 17), 257}, // 540 IsValidReserveId
  {IR(35435, 5), 230}, // 541 Kill
  {IR(35352, 6), 226}, // 542 Label
  {IR(34252, 14), 149}, // 543 LessOrGreater
  {IR(35471, 14), 234}, // 544 LifetimeStart
  {IR(35485, 13), 235}, // 545 LifetimeStop
  {IR(31665, 5), 8}, // 546 Line
  {IR(32872, 5), 54}, // 547 Load
  {IR(34323, 11), 155}, // 548 LogicalAnd
  {IR(34284, 13), 152}, // 549 LogicalEqual
  {IR(34334, 11), 156}, // 550 LogicalNot
  {IR(34297, 16), 153}, // 551 LogicalNotEqual
  {IR(34313, 10), 154}, // 552 LogicalOr
  {IR(52096, 17), 806}, // 553 LoopControlINTEL
  {IR(35292, 10), 224}, // 554 LoopMerge
  {IR(54686, 18), 891}, // 555 MaskedGatherINTEL
  {IR(54704, 19), 892}, // 556 MaskedScatterINTEL
  {IR(34121, 18), 135}, // 557 MatrixTimesMatrix
  {IR(34067, 18), 132}, // 558 MatrixTimesScalar
  {IR(34103, 18), 134}, // 559 MatrixTimesVector
  {IR(33052, 15), 65}, // 560 MemberDecorate
  {IR(39979, 20), 445}, // 561 MemberDecorateIdEXT
  {IR(45393, 21), 643}, // 562 MemberDecorateString
  {IR(45414, 27), 643}, // 563 MemberDecorateStringGOOGLE
  {IR(31647, 11), 6}, // 564 MemberName
  {IR(35029, 14), 206}, // 565 MemoryBarrier
  {IR(31812, 12), 12}, // 566 MemoryModel
  {IR(36815, 19), 302}, // 567 MemoryNamedBarrier
  {IR(36834, 16), 303}, // 568 ModuleProcessed
  {IR(31642, 5), 5}, // 569 Name
  {IR(36792, 23), 301}, // 570 NamedBarrierInitialize
  {IR(36586, 7), 290}, // 571 NoLine
  {IR(39776, 27), 435}, // 572 NodePayloadArrayLengthAMDX
  {IR(31438, 4), 0}, // 573 Nop
  {IR(34763, 4), 186}, // 574 Not
  {IR(34266, 8), 150}, // 575 Ordered
  {IR(34139, 13), 136}, // 576 OuterProduct
  {IR(17481, 11), 880}, // 577 PauseINTEL
  {IR(35258, 4), 223}, // 578 Phi
  {IR(40037, 10), 449}, // 579 PoisonKHR
  {IR(54467, 20), 878}, // 580 PredicatedLoadINTEL
  {IR(54487, 21), 879}, // 581 PredicatedStoreINTEL
  {IR(32942, 15), 60}, // 582 PtrAccessChain
  {IR(52531, 30), 821}, // 583 PtrCastToCrossWorkgroupALTERA
  {IR(52561, 29), 821}, // 584 PtrCastToCrossWorkgroupINTEL
  {IR(33896, 17), 111}, // 585 PtrCastToGeneric
  {IR(37682, 8), 343}, // 586 PtrDiff
  {IR(37661, 9), 341}, // 587 PtrEqual
  {IR(37670, 12), 342}, // 588 PtrNotEqual
  {IR(33824, 14), 106}, // 589 QuantizeToF16
  {IR(44195, 17), 590}, // 590 RawAccessChainNV
  {IR(38970, 31), 401}, // 591 RayQueryConfirmIntersectionKHR
  {IR(38938, 32), 400}, // 592 RayQueryGenerateIntersectionKHR
  {IR(42949, 23), 547}, // 593 RayQueryGetClusterIdNV
  {IR(53043, 39), 834}, // 594 RayQueryGetIntersectionBarycentricsKHR
  {IR(53118, 46), 836}, // 595 RayQueryGetIntersectionCandidateAABBOpaqueKHR
  {IR(42914, 35), 547}, // 596 RayQueryGetIntersectionClusterIdNV
  {IR(53082, 36), 835}, // 597 RayQueryGetIntersectionFrontFaceKHR
  {IR(52962, 40), 832}, // 598 RayQueryGetIntersectionGeometryIndexKHR
  {IR(40213, 54), 456}, // 599 RayQueryGetIntersectionInstanceCustomIndexAtLevelAMDX
  {IR(52814, 46), 829}, // 600 RayQueryGetIntersectionInstanceCustomIndexKHR
  {IR(40267, 45), 457}, // 601 RayQueryGetIntersectionInstanceIdAtLevelAMDX
  {IR(52860, 37), 830}, // 602 RayQueryGetIntersectionInstanceIdKHR
  {IR(40172, 41), 455}, // 603 RayQueryGetIntersectionInstanceLevelAMDX
  {IR(52897, 65), 831}, // 604 RayQueryGetIntersectionInstanceShaderBindingTableRecordOffsetKHR
  {IR(44362, 37), 595}, // 605 RayQueryGetIntersectionLSSHitValueNV
  {IR(44290, 38), 593}, // 606 RayQueryGetIntersectionLSSPositionsNV
  {IR(44328, 34), 594}, // 607 RayQueryGetIntersectionLSSRadiiNV
  {IR(53164, 45), 837}, // 608 RayQueryGetIntersectionObjectRayDirectionKHR
  {IR(53209, 42), 838}, // 609 RayQueryGetIntersectionObjectRayOriginKHR
  {IR(40312, 48), 458}, // 610 RayQueryGetIntersectionObjectToWorldAtLevelAMDX
  {IR(53312, 40), 841}, // 611 RayQueryGetIntersectionObjectToWorldKHR
  {IR(53002, 41), 833}, // 612 RayQueryGetIntersectionPrimitiveIndexKHR
  {IR(44212, 40), 591}, // 613 RayQueryGetIntersectionSpherePositionNV
  {IR(44252, 38), 592}, // 614 RayQueryGetIntersectionSphereRadiusNV
  {IR(52786, 28), 828}, // 615 RayQueryGetIntersectionTKHR
  {IR(42789, 50), 544}, // 616 RayQueryGetIntersectionTriangleVertexPositionsKHR
  {IR(39020, 31), 403}, // 617 RayQueryGetIntersectionTypeKHR
  {IR(40360, 48), 459}, // 618 RayQueryGetIntersectionWorldToObjectAtLevelAMDX
  {IR(53352, 40), 842}, // 619 RayQueryGetIntersectionWorldToObjectKHR
  {IR(52763, 23), 827}, // 620 RayQueryGetRayFlagsKHR
  {IR(52741, 22), 826}, // 621 RayQueryGetRayTMinKHR
  {IR(53251, 32), 839}, // 622 RayQueryGetWorldRayDirectionKHR
  {IR(53283, 29), 840}, // 623 RayQueryGetWorldRayOriginKHR
  {IR(38895, 22), 398}, // 624 RayQueryInitializeKHR
  {IR(44570, 19), 603}, // 625 RayQueryIsLSSHitNV
  {IR(44548, 22), 602}, // 626 RayQueryIsSphereHitNV
  {IR(39001, 19), 402}, // 627 RayQueryProceedKHR
  {IR(38917, 21), 399}, // 628 RayQueryTerminateKHR
  {IR(39660, 13), 430}, // 629 ReadClockKHR
  {IR(35675, 9), 249}, // 630 ReadPipe
  {IR(52649, 23), 823}, // 631 ReadPipeBlockingALTERA
  {IR(52672, 22), 823}, // 632 ReadPipeBlockingINTEL
  {IR(36123, 13), 271}, // 633 ReleaseEvent
  {IR(42113, 25), 518}, // 634 ReorderThreadWithHintEXT
  {IR(41245, 24), 491}, // 635 ReorderThreadWithHintNV
  {IR(42138, 30), 519}, // 636 ReorderThreadWithHitObjectEXT
  {IR(41216, 29), 490}, // 637 ReorderThreadWithHitObjectNV
  {IR(42671, 22), 538}, // 638 ReportIntersectionKHR
  {IR(42693, 21), 538}, // 639 ReportIntersectionNV
  {IR(35729, 23), 253}, // 640 ReserveReadPipePackets
  {IR(35752, 24), 254}, // 641 ReserveWritePipePackets
  {IR(35694, 17), 251}, // 642 ReservedReadPipe
  {IR(35711, 18), 252}, // 643 ReservedWritePipe
  {IR(50623, 19), 764}, // 644 RestoreMemoryINTEL
  {IR(36111, 12), 270}, // 645 RetainEvent
  {IR(35440, 7), 231}, // 646 Return
  {IR(35447, 12), 232}, // 647 ReturnValue
  {IR(54668, 18), 890}, // 648 RoundFToTF32INTEL
  {IR(33806, 9), 104}, // 649 SConvert
  {IR(34014, 5), 124}, // 650 SDiv
  {IR(38482, 5), 383}, // 651 SDot
  {IR(38523, 11), 386}, // 652 SDotAccSat
  {IR(38534, 14), 386}, // 653 SDotAccSatKHR
  {IR(38487, 8), 383}, // 654 SDotKHR
  {IR(34382, 13), 161}, // 655 SGreaterThan
  {IR(34413, 18), 163}, // 656 SGreaterThanEqual
  {IR(34441, 10), 165}, // 657 SLessThan
  {IR(34466, 15), 167}, // 658 SLessThanEqual
  {IR(34034, 5), 128}, // 659 SMod
  {IR(34190, 13), 141}, // 660 SMulExtended
  {IR(33963, 8), 115}, // 661 SNegate
  {IR(34029, 5), 127}, // 662 SRem
  {IR(38508, 6), 385}, // 663 SUDot
  {IR(38573, 12), 388}, // 664 SUDotAccSat
  {IR(38585, 15), 388}, // 665 SUDotAccSatKHR
  {IR(38514, 9), 385}, // 666 SUDotKHR
  {IR(33290, 13), 77}, // 667 SampledImage
  {IR(44114, 29), 589}, // 668 SamplerImageAddressingModeNV
  {IR(33852, 15), 108}, // 669 SatConvertSToU
  {IR(33867, 15), 109}, // 670 SatConvertUToS
  {IR(50607, 16), 763}, // 671 SaveMemoryINTEL
  {IR(34345, 7), 157}, // 672 Select
  {IR(35337, 15), 225}, // 673 SelectionMerge
  {IR(41565, 18), 501}, // 674 SetMeshOutputsEXT
  {IR(36165, 19), 274}, // 675 SetUserEventStatus
  {IR(34714, 17), 182}, // 676 ShiftLeftLogical
  {IR(34693, 21), 181}, // 677 ShiftRightArithmetic
  {IR(34675, 18), 180}, // 678 ShiftRightLogical
  {IR(34241, 11), 148}, // 679 SignBitSet
  {IR(36646, 7), 294}, // 680 SizeOf
  {IR(31619, 7), 3}, // 681 Source
  {IR(31500, 16), 2}, // 682 SourceContinued
  {IR(31626, 16), 4}, // 683 SourceExtension
  {IR(32637, 13), 45}, // 684 SpecConstant
  {IR(54343, 30), 875}, // 685 SpecConstantArchitectureINTEL
  {IR(54410, 30), 876}, // 686 SpecConstantCapabilitiesINTEL
  {IR(32650, 22), 46}, // 687 SpecConstantComposite
  {IR(53486, 36), 847}, // 688 SpecConstantCompositeContinuedINTEL
  {IR(38814, 34), 395}, // 689 SpecConstantCompositeReplicateEXT
  {IR(40017, 20), 448}, // 690 SpecConstantDataKHR
  {IR(32619, 18), 44}, // 691 SpecConstantFalse
  {IR(32713, 15), 47}, // 692 SpecConstantOp
  {IR(39845, 23), 438}, // 693 SpecConstantStringAMDX
  {IR(54319, 24), 874}, // 694 SpecConstantTargetINTEL
  {IR(32602, 17), 43}, // 695 SpecConstantTrue
  {IR(37736, 25), 346}, // 696 StencilAttachmentReadEXT
  {IR(53926, 25), 860}, // 697 StochasticRoundFToFINTEL
  {IR(32877, 6), 55}, // 698 Store
  {IR(31658, 7), 7}, // 699 String
  {IR(54008, 25), 863}, // 700 Subgroup2DBlockLoadINTEL
  {IR(54033, 34), 864}, // 701 Subgroup2DBlockLoadTransformINTEL
  {IR(54067, 34), 865}, // 702 Subgroup2DBlockLoadTransposeINTEL
  {IR(54101, 29), 866}, // 703 Subgroup2DBlockPrefetchINTEL
  {IR(54130, 26), 867}, // 704 Subgroup2DBlockStoreINTEL
  {IR(38234, 20), 373}, // 705 SubgroupAllEqualKHR
  {IR(38204, 15), 371}, // 706 SubgroupAllKHR
  {IR(38219, 15), 372}, // 707 SubgroupAnyKHR
  {IR(49125, 30), 727}, // 708 SubgroupAvcBmeInitializeINTEL
  {IR(49095, 30), 726}, // 709 SubgroupAvcFmeInitializeINTEL
  {IR(47530, 35), 696}, // 710 SubgroupAvcImeAdjustRefOffsetINTEL
  {IR(47565, 39), 697}, // 711 SubgroupAvcImeConvertToMcePayloadINTEL
  {IR(48206, 38), 710}, // 712 SubgroupAvcImeConvertToMceResultINTEL
  {IR(47829, 45), 703}, // 713 SubgroupAvcImeEvaluateWithDualReferenceINTEL
  {IR(47929, 53), 705}, // 714 SubgroupAvcImeEvaluateWithDualReferenceStreaminINTEL
  {IR(48150, 56), 709}, // 715 SubgroupAvcImeEvaluateWithDualReferenceStreaminoutINTEL
  {IR(48038, 54), 707}, // 716 SubgroupAvcImeEvaluateWithDualReferenceStreamoutINTEL
  {IR(47782, 47), 702}, // 717 SubgroupAvcImeEvaluateWithSingleReferenceINTEL
  {IR(47874, 55), 704}, // 718 SubgroupAvcImeEvaluateWithSingleReferenceStreaminINTEL
  {IR(48092, 58), 708}, // 719 SubgroupAvcImeEvaluateWithSingleReferenceStreaminoutINTEL
  {IR(47982, 56), 706}, // 720 SubgroupAvcImeEvaluateWithSingleReferenceStreamoutINTEL
  {IR(48838, 36), 721}, // 721 SubgroupAvcImeGetBorderReachedINTEL
  {IR(48290, 44), 712}, // 722 SubgroupAvcImeGetDualReferenceStreaminINTEL
  {IR(48244, 46), 711}, // 723 SubgroupAvcImeGetSingleReferenceStreaminINTEL
  {IR(48705, 66), 719}, // 724 SubgroupAvcImeGetStreamoutDualReferenceMajorShapeDistortionsINTEL
  {IR(48637, 68), 718}, // 725 SubgroupAvcImeGetStreamoutDualReferenceMajorShapeMotionVectorsINTEL
  {IR(48771, 67), 720}, // 726 SubgroupAvcImeGetStreamoutDualReferenceMajorShapeReferenceIdsINTEL
  {IR(48500, 68), 716}, // 727 SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeDistortionsINTEL
  {IR(48430, 70), 715}, // 728 SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeMotionVectorsINTEL
  {IR(48568, 69), 717}, // 729 SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeReferenceIdsINTEL
  {IR(48874, 48), 722}, // 730 SubgroupAvcImeGetTruncatedSearchIndicationINTEL
  {IR(48922, 59), 723}, // 731 SubgroupAvcImeGetUnidirectionalEarlySearchTerminationINTEL
  {IR(49039, 56), 725}, // 732 SubgroupAvcImeGetWeightingPatternMinimumDistortionINTEL
  {IR(48981, 58), 724}, // 733 SubgroupAvcImeGetWeightingPatternMinimumMotionVectorINTEL
  {IR(47393, 30), 692}, // 734 SubgroupAvcImeInitializeINTEL
  {IR(47497, 33), 695}, // 735 SubgroupAvcImeRefWindowSizeINTEL
  {IR(47461, 36), 694}, // 736 SubgroupAvcImeSetDualReferenceINTEL
  {IR(47694, 54), 700}, // 737 SubgroupAvcImeSetEarlySearchTerminationThresholdINTEL
  {IR(47604, 43), 698}, // 738 SubgroupAvcImeSetMaxMotionVectorCountINTEL
  {IR(47423, 38), 693}, // 739 SubgroupAvcImeSetSingleReferenceINTEL
  {IR(47647, 47), 699}, // 740 SubgroupAvcImeSetUnidirectionalMixDisableINTEL
  {IR(47748, 34), 701}, // 741 SubgroupAvcImeSetWeightedSadINTEL
  {IR(48383, 47), 714}, // 742 SubgroupAvcImeStripDualReferenceStreamoutINTEL
  {IR(48334, 49), 713}, // 743 SubgroupAvcImeStripSingleReferenceStreamoutINTEL
  {IR(46783, 39), 677}, // 744 SubgroupAvcMceConvertToImePayloadINTEL
  {IR(46822, 38), 678}, // 745 SubgroupAvcMceConvertToImeResultINTEL
  {IR(46860, 39), 679}, // 746 SubgroupAvcMceConvertToRefPayloadINTEL
  {IR(46899, 38), 680}, // 747 SubgroupAvcMceConvertToRefResultINTEL
  {IR(46937, 39), 681}, // 748 SubgroupAvcMceConvertToSicPayloadINTEL
  {IR(46976, 38), 682}, // 749 SubgroupAvcMceConvertToSicResultINTEL
  {IR(47089, 43), 685}, // 750 SubgroupAvcMceGetBestInterDistortionsINTEL
  {IR(46221, 50), 666}, // 751 SubgroupAvcMceGetDefaultHighPenaltyCostTableINTEL
  {IR(45819, 60), 658}, // 752 SubgroupAvcMceGetDefaultInterBaseMultiReferencePenaltyINTEL
  {IR(46019, 51), 662}, // 753 SubgroupAvcMceGetDefaultInterDirectionPenaltyINTEL
  {IR(46165, 56), 665}, // 754 SubgroupAvcMceGetDefaultInterMotionVectorCostTableINTEL
  {IR(45932, 47), 660}, // 755 SubgroupAvcMceGetDefaultInterShapePenaltyINTEL
  {IR(46520, 56), 672}, // 756 SubgroupAvcMceGetDefaultIntraChromaModeBasePenaltyINTEL
  {IR(46419, 50), 670}, // 757 SubgroupAvcMceGetDefaultIntraLumaModePenaltyINTEL
  {IR(46114, 51), 664}, // 758 SubgroupAvcMceGetDefaultIntraLumaShapePenaltyINTEL
  {IR(46323, 49), 668}, // 759 SubgroupAvcMceGetDefaultLowPenaltyCostTableINTEL
  {IR(46271, 52), 667}, // 760 SubgroupAvcMceGetDefaultMediumPenaltyCostTableINTEL
  {IR(46469, 51), 671}, // 761 SubgroupAvcMceGetDefaultNonDcLumaIntraPenaltyINTEL
  {IR(47208, 38), 688}, // 762 SubgroupAvcMceGetInterDirectionsINTEL
  {IR(47050, 39), 684}, // 763 SubgroupAvcMceGetInterDistortionsINTEL
  {IR(47132, 38), 686}, // 764 SubgroupAvcMceGetInterMajorShapeINTEL
  {IR(47170, 38), 687}, // 765 SubgroupAvcMceGetInterMinorShapeINTEL
  {IR(47246, 45), 689}, // 766 SubgroupAvcMceGetInterMotionVectorCountINTEL
  {IR(47291, 40), 690}, // 767 SubgroupAvcMceGetInterReferenceIdsINTEL
  {IR(47331, 62), 691}, // 768 SubgroupAvcMceGetInterReferenceInterlacedFieldPolaritiesINTEL
  {IR(47014, 36), 683}, // 769 SubgroupAvcMceGetMotionVectorsINTEL
  {IR(46576, 33), 673}, // 770 SubgroupAvcMceSetAcOnlyHaarINTEL
  {IR(46722, 61), 676}, // 771 SubgroupAvcMceSetDualReferenceInterlacedFieldPolaritiesINTEL
  {IR(45879, 53), 659}, // 772 SubgroupAvcMceSetInterBaseMultiReferencePenaltyINTEL
  {IR(46070, 44), 663}, // 773 SubgroupAvcMceSetInterDirectionPenaltyINTEL
  {IR(45979, 40), 661}, // 774 SubgroupAvcMceSetInterShapePenaltyINTEL
  {IR(46372, 47), 669}, // 775 SubgroupAvcMceSetMotionVectorCostFunctionINTEL
  {IR(46661, 61), 675}, // 776 SubgroupAvcMceSetSingleReferenceInterlacedFieldPolarityINTEL
  {IR(46609, 52), 674}, // 777 SubgroupAvcMceSetSourceInterlacedFieldPolarityINTEL
  {IR(49155, 39), 728}, // 778 SubgroupAvcRefConvertToMcePayloadINTEL
  {IR(49477, 38), 735}, // 779 SubgroupAvcRefConvertToMceResultINTEL
  {IR(49330, 45), 732}, // 780 SubgroupAvcRefEvaluateWithDualReferenceINTEL
  {IR(49375, 46), 733}, // 781 SubgroupAvcRefEvaluateWithMultiReferenceINTEL
  {IR(49421, 56), 734}, // 782 SubgroupAvcRefEvaluateWithMultiReferenceInterlacedINTEL
  {IR(49283, 47), 731}, // 783 SubgroupAvcRefEvaluateWithSingleReferenceINTEL
  {IR(49194, 46), 729}, // 784 SubgroupAvcRefSetBidirectionalMixDisableINTEL
  {IR(49240, 43), 730}, // 785 SubgroupAvcRefSetBilinearFilterEnableINTEL
  {IR(49613, 42), 739}, // 786 SubgroupAvcSicConfigureIpeLumaChromaINTEL
  {IR(49577, 36), 738}, // 787 SubgroupAvcSicConfigureIpeLumaINTEL
  {IR(49545, 32), 737}, // 788 SubgroupAvcSicConfigureSkcINTEL
  {IR(49694, 39), 741}, // 789 SubgroupAvcSicConvertToMcePayloadINTEL
  {IR(50234, 38), 753}, // 790 SubgroupAvcSicConvertToMceResultINTEL
  {IR(50009, 31), 748}, // 791 SubgroupAvcSicEvaluateIpeINTEL
  {IR(50087, 45), 750}, // 792 SubgroupAvcSicEvaluateWithDualReferenceINTEL
  {IR(50132, 46), 751}, // 793 SubgroupAvcSicEvaluateWithMultiReferenceINTEL
  {IR(50178, 56), 752}, // 794 SubgroupAvcSicEvaluateWithMultiReferenceInterlacedINTEL
  {IR(50040, 47), 749}, // 795 SubgroupAvcSicEvaluateWithSingleReferenceINTEL
  {IR(50351, 46), 756}, // 796 SubgroupAvcSicGetBestIpeChromaDistortionINTEL
  {IR(50307, 44), 755}, // 797 SubgroupAvcSicGetBestIpeLumaDistortionINTEL
  {IR(50572, 35), 761}, // 798 SubgroupAvcSicGetInterRawSadsINTEL
  {IR(50438, 36), 758}, // 799 SubgroupAvcSicGetIpeChromaModeINTEL
  {IR(50272, 35), 754}, // 800 SubgroupAvcSicGetIpeLumaShapeINTEL
  {IR(49655, 39), 740}, // 801 SubgroupAvcSicGetMotionVectorMaskINTEL
  {IR(50397, 41), 757}, // 802 SubgroupAvcSicGetPackedIpeLumaModesINTEL
  {IR(50474, 50), 759}, // 803 SubgroupAvcSicGetPackedSkcLumaCountThresholdINTEL
  {IR(50524, 48), 760}, // 804 SubgroupAvcSicGetPackedSkcLumaSumThresholdINTEL
  {IR(49515, 30), 736}, // 805 SubgroupAvcSicInitializeINTEL
  {IR(49875, 43), 745}, // 806 SubgroupAvcSicSetBilinearFilterEnableINTEL
  {IR(49966, 43), 747}, // 807 SubgroupAvcSicSetBlockBasedRawSkipSadINTEL
  {IR(49825, 50), 744}, // 808 SubgroupAvcSicSetIntraChromaModeCostFunctionINTEL
  {IR(49777, 48), 743}, // 809 SubgroupAvcSicSetIntraLumaModeCostFunctionINTEL
  {IR(49733, 44), 742}, // 810 SubgroupAvcSicSetIntraLumaShapePenaltyINTEL
  {IR(49918, 48), 746}, // 811 SubgroupAvcSicSetSkcForwardTransformEnableINTEL
  {IR(7135, 18), 364}, // 812 SubgroupBallotKHR
  {IR(16886, 28), 859}, // 813 SubgroupBitcastShuffleINTEL
  {IR(53981, 27), 862}, // 814 SubgroupBlockPrefetchINTEL
  {IR(44825, 23), 613}, // 815 SubgroupBlockReadINTEL
  {IR(44848, 24), 614}, // 816 SubgroupBlockWriteINTEL
  {IR(38071, 27), 365}, // 817 SubgroupFirstInvocationKHR
  {IR(44872, 28), 615}, // 818 SubgroupImageBlockReadINTEL
  {IR(44900, 29), 616}, // 819 SubgroupImageBlockWriteINTEL
  {IR(44929, 33), 617}, // 820 SubgroupImageMediaBlockReadINTEL
  {IR(44962, 34), 618}, // 821 SubgroupImageMediaBlockWriteINTEL
  {IR(17171, 38), 868}, // 822 SubgroupMatrixMultiplyAccumulateINTEL
  {IR(38254, 26), 375}, // 823 SubgroupReadInvocationKHR
  {IR(44753, 25), 610}, // 824 SubgroupShuffleDownINTEL
  {IR(14595, 21), 609}, // 825 SubgroupShuffleINTEL
  {IR(44778, 23), 611}, // 826 SubgroupShuffleUpINTEL
  {IR(44801, 24), 612}, // 827 SubgroupShuffleXorINTEL
  {IR(35428, 7), 229}, // 828 Switch
  {IR(53740, 24), 855}, // 829 TaskSequenceAsyncALTERA
  {IR(53764, 23), 855}, // 830 TaskSequenceAsyncINTEL
  {IR(53691, 25), 854}, // 831 TaskSequenceCreateALTERA
  {IR(53716, 24), 854}, // 832 TaskSequenceCreateINTEL
  {IR(53787, 22), 856}, // 833 TaskSequenceGetALTERA
  {IR(53809, 21), 856}, // 834 TaskSequenceGetINTEL
  {IR(53830, 26), 857}, // 835 TaskSequenceReleaseALTERA
  {IR(53856, 25), 857}, // 836 TaskSequenceReleaseINTEL
  {IR(43901, 27), 580}, // 837 TensorLayoutSetBlockSizeNV
  {IR(43765, 28), 573}, // 838 TensorLayoutSetClampValueNV
  {IR(43694, 27), 570}, // 839 TensorLayoutSetDimensionNV
  {IR(43721, 24), 571}, // 840 TensorLayoutSetStrideNV
  {IR(43745, 20), 572}, // 841 TensorLayoutSliceNV
  {IR(37846, 19), 350}, // 842 TensorQuerySizeARM
  {IR(37817, 14), 348}, // 843 TensorReadARM
  {IR(43881, 20), 579}, // 844 TensorViewSetClipNV
  {IR(43812, 25), 575}, // 845 TensorViewSetDimensionNV
  {IR(43837, 22), 576}, // 846 TensorViewSetStrideNV
  {IR(37831, 15), 349}, // 847 TensorWriteARM
  {IR(37958, 20), 359}, // 848 TerminateInvocation
  {IR(38419, 16), 382}, // 849 TerminateRayKHR
  {IR(42735, 15), 540}, // 850 TerminateRayNV
  {IR(42758, 14), 542}, // 851 TraceMotionNV
  {IR(42750, 8), 541}, // 852 TraceNV
  {IR(38331, 12), 378}, // 853 TraceRayKHR
  {IR(42772, 17), 543}, // 854 TraceRayMotionNV
  {IR(33280, 10), 76}, // 855 Transpose
  {IR(42839, 29), 545}, // 856 TypeAccelerationStructureKHR
  {IR(42868, 28), 545}, // 857 TypeAccelerationStructureNV
  {IR(32229, 10), 25}, // 858 TypeArray
  {IR(45738, 37), 655}, // 859 TypeAvcImeDualReferenceStreaminINTEL
  {IR(45473, 23), 646}, // 860 TypeAvcImePayloadINTEL
  {IR(45655, 44), 653}, // 861 TypeAvcImeResultDualReferenceStreamoutINTEL
  {IR(45587, 22), 651}, // 862 TypeAvcImeResultINTEL
  {IR(45609, 46), 652}, // 863 TypeAvcImeResultSingleReferenceStreamoutINTEL
  {IR(45699, 39), 654}, // 864 TypeAvcImeSingleReferenceStreaminINTEL
  {IR(45542, 23), 649}, // 865 TypeAvcMcePayloadINTEL
  {IR(45565, 22), 650}, // 866 TypeAvcMceResultINTEL
  {IR(45496, 23), 647}, // 867 TypeAvcRefPayloadINTEL
  {IR(45775, 22), 656}, // 868 TypeAvcRefResultINTEL
  {IR(45519, 23), 648}, // 869 TypeAvcSicPayloadINTEL
  {IR(45797, 22), 657}, // 870 TypeAvcSicResultINTEL
  {IR(31991, 9), 17}, // 871 TypeBool
  {IR(39920, 14), 441}, // 872 TypeBufferEXT
  {IR(53406, 23), 844}, // 873 TypeBufferSurfaceINTEL
  {IR(38600, 25), 389}, // 874 TypeCooperativeMatrixKHR
  {IR(43161, 24), 555}, // 875 TypeCooperativeMatrixNV
  {IR(43928, 31), 581}, // 876 TypeCooperativeVectorMatrixEXT
  {IR(41324, 24), 494}, // 877 TypeCooperativeVectorNV
  {IR(32344, 16), 32}, // 878 TypeDeviceEvent
  {IR(32334, 10), 31}, // 879 TypeEvent
  {IR(32045, 10), 19}, // 880 TypeFloat
  {IR(32393, 19), 36}, // 881 TypeForwardPointer
  {IR(32321, 13), 30}, // 882 TypeFunction
  {IR(37945, 13), 357}, // 883 TypeGraphARM
  {IR(42096, 17), 517}, // 884 TypeHitObjectEXT
  {IR(41269, 16), 492}, // 885 TypeHitObjectNV
  {IR(32190, 10), 22}, // 886 TypeImage
  {IR(32000, 8), 18}, // 887 TypeInt
  {IR(32066, 11), 21}, // 888 TypeMatrix
  {IR(36775, 17), 300}, // 889 TypeNamedBarrier
  {IR(39722, 25), 433}, // 890 TypeNodePayloadArrayAMDX
  {IR(32267, 11), 28}, // 891 TypeOpaque
  {IR(32384, 9), 35}, // 892 TypePipe
  {IR(36653, 16), 295}, // 893 TypePipeStorage
  {IR(32309, 12), 29}, // 894 TypePointer
  {IR(32374, 10), 34}, // 895 TypeQueue
  {IR(38879, 16), 397}, // 896 TypeRayQueryKHR
  {IR(32360, 14), 33}, // 897 TypeReserveId
  {IR(32239, 17), 26}, // 898 TypeRuntimeArray
  {IR(32212, 17), 24}, // 899 TypeSampledImage
  {IR(32200, 12), 23}, // 900 TypeSampler
  {IR(32256, 11), 27}, // 901 TypeStruct
  {IR(53429, 25), 845}, // 902 TypeStructContinuedINTEL
  {IR(53881, 23), 858}, // 903 TypeTaskSequenceALTERA
  {IR(53904, 22), 858}, // 904 TypeTaskSequenceINTEL
  {IR(37761, 14), 347}, // 905 TypeTensorARM
  {IR(43637, 19), 567}, // 906 TypeTensorLayoutNV
  {IR(43656, 17), 568}, // 907 TypeTensorViewNV
  {IR(37978, 22), 360}, // 908 TypeUntypedPointerKHR
  {IR(32055, 11), 20}, // 909 TypeVector
  {IR(41308, 16), 494}, // 910 TypeVectorIdEXT
  {IR(45455, 18), 645}, // 911 TypeVmeImageINTEL
  {IR(31982, 9), 16}, // 912 TypeVoid
  {IR(45084, 13), 624}, // 913 UAddSatINTEL
  {IR(45111, 14), 626}, // 914 UAverageINTEL
  {IR(45146, 21), 628}, // 915 UAverageRoundedINTEL
  {IR(33797, 9), 103}, // 916 UConvert
  {IR(44996, 24), 619}, // 917 UCountLeadingZerosINTEL
  {IR(45020, 25), 620}, // 918 UCountTrailingZerosINTEL
  {IR(34009, 5), 123}, // 919 UDiv
  {IR(38495, 5), 384}, // 920 UDot
  {IR(38548, 11), 387}, // 921 UDotAccSat
  {IR(38559, 14), 387}, // 922 UDotAccSatKHR
  {IR(38500, 8), 384}, // 923 UDotKHR
  {IR(34369, 13), 160}, // 924 UGreaterThan
  {IR(34395, 18), 162}, // 925 UGreaterThanEqual
  {IR(34431, 10), 164}, // 926 ULessThan
  {IR(34451, 15), 166}, // 927 ULessThanEqual
  {IR(34024, 5), 126}, // 928 UMod
  {IR(45208, 15), 632}, // 929 UMul32x16INTEL
  {IR(34177, 13), 140}, // 930 UMulExtended
  {IR(45180, 13), 630}, // 931 USubSatINTEL
  {IR(31494, 6), 1}, // 932 Undef
  {IR(34274, 10), 151}, // 933 Unordered
  {IR(35459, 12), 233}, // 934 Unreachable
  {IR(38019, 22), 362}, // 935 UntypedAccessChainKHR
  {IR(38156, 22), 368}, // 936 UntypedArrayLengthKHR
  {IR(38306, 25), 377}, // 937 UntypedGroupAsyncCopyKHR
  {IR(39951, 28), 444}, // 938 UntypedImageTexelPointerEXT
  {IR(38041, 30), 363}, // 939 UntypedInBoundsAccessChainKHR
  {IR(38123, 33), 367}, // 940 UntypedInBoundsPtrAccessChainKHR
  {IR(38178, 19), 369}, // 941 UntypedPrefetchKHR
  {IR(38098, 25), 366}, // 942 UntypedPtrAccessChainKHR
  {IR(38000, 19), 361}, // 943 UntypedVariableKHR
  {IR(17237, 32), 870}, // 944 UntypedVariableLengthArrayINTEL
  {IR(32805, 9), 52}, // 945 Variable
  {IR(15051, 25), 762}, // 946 VariableLengthArrayINTEL
  {IR(33162, 21), 69}, // 947 VectorExtractDynamic
  {IR(33183, 20), 70}, // 948 VectorInsertDynamic
  {IR(33203, 14), 71}, // 949 VectorShuffle
  {IR(34085, 18), 133}, // 950 VectorTimesMatrix
  {IR(34049, 18), 131}, // 951 VectorTimesScalar
  {IR(45441, 14), 644}, // 952 VmeImageINTEL
  {IR(41638, 33), 503}, // 953 WritePackedPrimitiveIndices4x8NV
  {IR(35684, 10), 250}, // 954 WritePipe
  {IR(52694, 24), 824}, // 955 WritePipeBlockingALTERA
  {IR(52718, 23), 824}, // 956 WritePipeBlockingINTEL
}};

// Extended instruction descriptions, ordered by (extinst enum, opcode value).
// The fields in order are:
//   enum value
//   operands, an IndexRange into kOperandSpans
//   name, a character-counting IndexRange into kStrings
//   capabilities, an IndexRange into kCapabilitySpans
static const std::array<ExtInstDesc, 501> kExtInstByValue{{
    {0,IR(835, 2),IR(54867, 5),IR(1, 0)}, // CALL in arm_experimental_ml_operations
    {0,IR(837, 10),IR(54872, 8),IR(1, 0)}, // MIN_SAD in arm_motion_engine_100
    {1,IR(837, 10),IR(54880, 13),IR(1, 0)}, // MIN_SAD_COST in arm_motion_engine_100
    {2,IR(471, 8),IR(54893, 8),IR(1, 0)}, // RAW_SAD in arm_motion_engine_100
    {0,IR(0, 0),IR(54901, 14),IR(1, 0)}, // DebugInfoNone in debuginfo
    {1,IR(52, 3),IR(54915, 21),IR(1, 0)}, // DebugCompilationUnit in debuginfo
    {2,IR(847, 3),IR(54988, 15),IR(1, 0)}, // DebugTypeBasic in debuginfo
    {3,IR(850, 3),IR(55037, 17),IR(1, 0)}, // DebugTypePointer in debuginfo
    {4,IR(853, 2),IR(55092, 19),IR(1, 0)}, // DebugTypeQualifier in debuginfo
    {5,IR(168, 2),IR(55111, 15),IR(1, 0)}, // DebugTypeArray in debuginfo
    {6,IR(261, 2),IR(55126, 16),IR(1, 0)}, // DebugTypeVector in debuginfo
    {7,IR(855, 6),IR(55142, 13),IR(1, 0)}, // DebugTypedef in debuginfo
    {8,IR(168, 2),IR(55155, 18),IR(1, 0)}, // DebugTypeFunction in debuginfo
    {9,IR(861, 9),IR(55173, 14),IR(1, 0)}, // DebugTypeEnum in debuginfo
    {10,IR(870, 9),IR(55225, 19),IR(1, 0)}, // DebugTypeComposite in debuginfo
    {11,IR(879, 10),IR(55244, 16),IR(1, 0)}, // DebugTypeMember in debuginfo
    {12,IR(889, 5),IR(55260, 21),IR(1, 0)}, // DebugTypeInheritance in debuginfo
    {13,IR(36, 2),IR(55281, 21),IR(1, 0)}, // DebugTypePtrToMember in debuginfo
    {14,IR(168, 2),IR(55302, 18),IR(1, 0)}, // DebugTypeTemplate in debuginfo
    {15,IR(894, 6),IR(55320, 27),IR(1, 0)}, // DebugTypeTemplateParameter in debuginfo
    {16,IR(900, 5),IR(55347, 35),IR(1, 0)}, // DebugTypeTemplateTemplateParameter in debuginfo
    {17,IR(905, 5),IR(55382, 31),IR(1, 0)}, // DebugTypeTemplateParameterPack in debuginfo
    {18,IR(879, 10),IR(55413, 20),IR(1, 0)}, // DebugGlobalVariable in debuginfo
    {19,IR(910, 8),IR(55433, 25),IR(1, 0)}, // DebugFunctionDeclaration in debuginfo
    {20,IR(918, 11),IR(55458, 14),IR(1, 0)}, // DebugFunction in debuginfo
    {21,IR(929, 5),IR(55472, 18),IR(1, 0)}, // DebugLexicalBlock in debuginfo
    {22,IR(934, 3),IR(55490, 31),IR(1, 0)}, // DebugLexicalBlockDiscriminator in debuginfo
    {23,IR(937, 2),IR(55521, 11),IR(1, 0)}, // DebugScope in debuginfo
    {24,IR(0, 0),IR(55532, 13),IR(1, 0)}, // DebugNoScope in debuginfo
    {25,IR(939, 3),IR(55545, 15),IR(1, 0)}, // DebugInlinedAt in debuginfo
    {26,IR(942, 7),IR(55602, 19),IR(1, 0)}, // DebugLocalVariable in debuginfo
    {27,IR(36, 2),IR(55621, 21),IR(1, 0)}, // DebugInlinedVariable in debuginfo
    {28,IR(33, 3),IR(55642, 13),IR(1, 0)}, // DebugDeclare in debuginfo
    {29,IR(375, 3),IR(55655, 11),IR(1, 0)}, // DebugValue in debuginfo
    {30,IR(949, 2),IR(55699, 15),IR(1, 0)}, // DebugOperation in debuginfo
    {31,IR(766, 1),IR(55714, 16),IR(1, 0)}, // DebugExpression in debuginfo
    {32,IR(951, 4),IR(55730, 14),IR(1, 0)}, // DebugMacroDef in debuginfo
    {33,IR(934, 3),IR(55744, 16),IR(1, 0)}, // DebugMacroUndef in debuginfo
    {1,IR(10, 1),IR(55760, 6),IR(1, 0)}, // Round in glsl_std_450
    {2,IR(10, 1),IR(55766, 10),IR(1, 0)}, // RoundEven in glsl_std_450
    {3,IR(10, 1),IR(55776, 6),IR(1, 0)}, // Trunc in glsl_std_450
    {4,IR(10, 1),IR(55782, 5),IR(1, 0)}, // FAbs in glsl_std_450
    {5,IR(10, 1),IR(55787, 5),IR(1, 0)}, // SAbs in glsl_std_450
    {6,IR(10, 1),IR(55792, 6),IR(1, 0)}, // FSign in glsl_std_450
    {7,IR(10, 1),IR(55798, 6),IR(1, 0)}, // SSign in glsl_std_450
    {8,IR(10, 1),IR(55804, 6),IR(1, 0)}, // Floor in glsl_std_450
    {9,IR(10, 1),IR(55810, 5),IR(1, 0)}, // Ceil in glsl_std_450
    {10,IR(10, 1),IR(55815, 6),IR(1, 0)}, // Fract in glsl_std_450
    {11,IR(10, 1),IR(55821, 8),IR(1, 0)}, // Radians in glsl_std_450
    {12,IR(10, 1),IR(55829, 8),IR(1, 0)}, // Degrees in glsl_std_450
    {13,IR(10, 1),IR(55837, 4),IR(1, 0)}, // Sin in glsl_std_450
    {14,IR(10, 1),IR(55841, 4),IR(1, 0)}, // Cos in glsl_std_450
    {15,IR(10, 1),IR(55845, 4),IR(1, 0)}, // Tan in glsl_std_450
    {16,IR(10, 1),IR(55849, 5),IR(1, 0)}, // Asin in glsl_std_450
    {17,IR(10, 1),IR(55854, 5),IR(1, 0)}, // Acos in glsl_std_450
    {18,IR(10, 1),IR(55859, 5),IR(1, 0)}, // Atan in glsl_std_450
    {19,IR(10, 1),IR(55864, 5),IR(1, 0)}, // Sinh in glsl_std_450
    {20,IR(10, 1),IR(55869, 5),IR(1, 0)}, // Cosh in glsl_std_450
    {21,IR(10, 1),IR(55874, 5),IR(1, 0)}, // Tanh in glsl_std_450
    {22,IR(10, 1),IR(55879, 6),IR(1, 0)}, // Asinh in glsl_std_450
    {23,IR(10, 1),IR(55885, 6),IR(1, 0)}, // Acosh in glsl_std_450
    {24,IR(10, 1),IR(55891, 6),IR(1, 0)}, // Atanh in glsl_std_450
    {25,IR(36, 2),IR(55897, 6),IR(1, 0)}, // Atan2 in glsl_std_450
    {26,IR(36, 2),IR(55903, 4),IR(1, 0)}, // Pow in glsl_std_450
    {27,IR(10, 1),IR(55907, 4),IR(1, 0)}, // Exp in glsl_std_450
    {28,IR(10, 1),IR(55911, 4),IR(1, 0)}, // Log in glsl_std_450
    {29,IR(10, 1),IR(55915, 5),IR(1, 0)}, // Exp2 in glsl_std_450
    {30,IR(10, 1),IR(55920, 5),IR(1, 0)}, // Log2 in glsl_std_450
    {31,IR(10, 1),IR(55925, 5),IR(1, 0)}, // Sqrt in glsl_std_450
    {32,IR(10, 1),IR(55930, 12),IR(1, 0)}, // InverseSqrt in glsl_std_450
    {33,IR(10, 1),IR(55942, 12),IR(1, 0)}, // Determinant in glsl_std_450
    {34,IR(10, 1),IR(55954, 14),IR(1, 0)}, // MatrixInverse in glsl_std_450
    {35,IR(36, 2),IR(55968, 5),IR(1, 0)}, // Modf in glsl_std_450
    {36,IR(10, 1),IR(55973, 11),IR(1, 0)}, // ModfStruct in glsl_std_450
    {37,IR(36, 2),IR(55984, 5),IR(1, 0)}, // FMin in glsl_std_450
    {38,IR(36, 2),IR(55989, 5),IR(1, 0)}, // UMin in glsl_std_450
    {39,IR(36, 2),IR(55994, 5),IR(1, 0)}, // SMin in glsl_std_450
    {40,IR(36, 2),IR(55999, 5),IR(1, 0)}, // FMax in glsl_std_450
    {41,IR(36, 2),IR(56004, 5),IR(1, 0)}, // UMax in glsl_std_450
    {42,IR(36, 2),IR(56009, 5),IR(1, 0)}, // SMax in glsl_std_450
    {43,IR(33, 3),IR(56014, 7),IR(1, 0)}, // FClamp in glsl_std_450
    {44,IR(33, 3),IR(56021, 7),IR(1, 0)}, // UClamp in glsl_std_450
    {45,IR(33, 3),IR(56028, 7),IR(1, 0)}, // SClamp in glsl_std_450
    {46,IR(33, 3),IR(56035, 5),IR(1, 0)}, // FMix in glsl_std_450
    {47,IR(33, 3),IR(56040, 5),IR(1, 0)}, // IMix in glsl_std_450
    {48,IR(36, 2),IR(56045, 5),IR(1, 0)}, // Step in glsl_std_450
    {49,IR(33, 3),IR(56050, 11),IR(1, 0)}, // SmoothStep in glsl_std_450
    {50,IR(33, 3),IR(56061, 4),IR(1, 0)}, // Fma in glsl_std_450
    {51,IR(36, 2),IR(56065, 6),IR(1, 0)}, // Frexp in glsl_std_450
    {52,IR(10, 1),IR(56071, 12),IR(1, 0)}, // FrexpStruct in glsl_std_450
    {53,IR(36, 2),IR(56083, 6),IR(1, 0)}, // Ldexp in glsl_std_450
    {54,IR(10, 1),IR(56089, 13),IR(1, 0)}, // PackSnorm4x8 in glsl_std_450
    {55,IR(10, 1),IR(56102, 13),IR(1, 0)}, // PackUnorm4x8 in glsl_std_450
    {56,IR(10, 1),IR(56115, 14),IR(1, 0)}, // PackSnorm2x16 in glsl_std_450
    {57,IR(10, 1),IR(56129, 14),IR(1, 0)}, // PackUnorm2x16 in glsl_std_450
    {58,IR(10, 1),IR(56143, 13),IR(1, 0)}, // PackHalf2x16 in glsl_std_450
    {59,IR(10, 1),IR(56156, 15),IR(358, 1)}, // PackDouble2x32 in glsl_std_450
    {60,IR(10, 1),IR(56171, 16),IR(1, 0)}, // UnpackSnorm2x16 in glsl_std_450
    {61,IR(10, 1),IR(56187, 16),IR(1, 0)}, // UnpackUnorm2x16 in glsl_std_450
    {62,IR(10, 1),IR(56203, 15),IR(1, 0)}, // UnpackHalf2x16 in glsl_std_450
    {63,IR(10, 1),IR(56218, 15),IR(1, 0)}, // UnpackSnorm4x8 in glsl_std_450
    {64,IR(10, 1),IR(56233, 15),IR(1, 0)}, // UnpackUnorm4x8 in glsl_std_450
    {65,IR(10, 1),IR(56248, 17),IR(358, 1)}, // UnpackDouble2x32 in glsl_std_450
    {66,IR(10, 1),IR(56265, 7),IR(1, 0)}, // Length in glsl_std_450
    {67,IR(36, 2),IR(56272, 9),IR(1, 0)}, // Distance in glsl_std_450
    {68,IR(36, 2),IR(56281, 6),IR(1, 0)}, // Cross in glsl_std_450
    {69,IR(10, 1),IR(56287, 10),IR(1, 0)}, // Normalize in glsl_std_450
    {70,IR(33, 3),IR(56297, 12),IR(1, 0)}, // FaceForward in glsl_std_450
    {71,IR(36, 2),IR(56309, 8),IR(1, 0)}, // Reflect in glsl_std_450
    {72,IR(33, 3),IR(56317, 8),IR(1, 0)}, // Refract in glsl_std_450
    {73,IR(10, 1),IR(56325, 9),IR(1, 0)}, // FindILsb in glsl_std_450
    {74,IR(10, 1),IR(56334, 9),IR(1, 0)}, // FindSMsb in glsl_std_450
    {75,IR(10, 1),IR(56343, 9),IR(1, 0)}, // FindUMsb in glsl_std_450
    {76,IR(10, 1),IR(56352, 22),IR(359, 1)}, // InterpolateAtCentroid in glsl_std_450
    {77,IR(36, 2),IR(56374, 20),IR(359, 1)}, // InterpolateAtSample in glsl_std_450
    {78,IR(36, 2),IR(56394, 20),IR(359, 1)}, // InterpolateAtOffset in glsl_std_450
    {79,IR(36, 2),IR(56414, 5),IR(1, 0)}, // NMin in glsl_std_450
    {80,IR(36, 2),IR(56419, 5),IR(1, 0)}, // NMax in glsl_std_450
    {81,IR(33, 3),IR(56424, 7),IR(1, 0)}, // NClamp in glsl_std_450
    {1,IR(399, 5),IR(6278, 7),IR(1, 0)}, // Kernel in nonsemantic_clspvreflection
    {2,IR(955, 5),IR(56431, 13),IR(1, 0)}, // ArgumentInfo in nonsemantic_clspvreflection
    {3,IR(605, 5),IR(56444, 22),IR(1, 0)}, // ArgumentStorageBuffer in nonsemantic_clspvreflection
    {4,IR(605, 5),IR(56466, 16),IR(1, 0)}, // ArgumentUniform in nonsemantic_clspvreflection
    {5,IR(569, 7),IR(56482, 25),IR(1, 0)}, // ArgumentPodStorageBuffer in nonsemantic_clspvreflection
    {6,IR(569, 7),IR(56507, 19),IR(1, 0)}, // ArgumentPodUniform in nonsemantic_clspvreflection
    {7,IR(605, 5),IR(56526, 24),IR(1, 0)}, // ArgumentPodPushConstant in nonsemantic_clspvreflection
    {8,IR(605, 5),IR(56550, 21),IR(1, 0)}, // ArgumentSampledImage in nonsemantic_clspvreflection
    {9,IR(605, 5),IR(56571, 21),IR(1, 0)}, // ArgumentStorageImage in nonsemantic_clspvreflection
    {10,IR(605, 5),IR(56592, 16),IR(1, 0)}, // ArgumentSampler in nonsemantic_clspvreflection
    {11,IR(605, 5),IR(56608, 18),IR(1, 0)}, // ArgumentWorkgroup in nonsemantic_clspvreflection
    {12,IR(33, 3),IR(56626, 26),IR(1, 0)}, // SpecConstantWorkgroupSize in nonsemantic_clspvreflection
    {13,IR(33, 3),IR(56652, 25),IR(1, 0)}, // SpecConstantGlobalOffset in nonsemantic_clspvreflection
    {14,IR(10, 1),IR(56677, 20),IR(1, 0)}, // SpecConstantWorkDim in nonsemantic_clspvreflection
    {15,IR(36, 2),IR(56697, 25),IR(1, 0)}, // PushConstantGlobalOffset in nonsemantic_clspvreflection
    {16,IR(36, 2),IR(56722, 30),IR(1, 0)}, // PushConstantEnqueuedLocalSize in nonsemantic_clspvreflection
    {17,IR(36, 2),IR(56752, 23),IR(1, 0)}, // PushConstantGlobalSize in nonsemantic_clspvreflection
    {18,IR(36, 2),IR(56775, 25),IR(1, 0)}, // PushConstantRegionOffset in nonsemantic_clspvreflection
    {19,IR(36, 2),IR(56800, 26),IR(1, 0)}, // PushConstantNumWorkgroups in nonsemantic_clspvreflection
    {20,IR(36, 2),IR(56826, 30),IR(1, 0)}, // PushConstantRegionGroupOffset in nonsemantic_clspvreflection
    {21,IR(33, 3),IR(56856, 26),IR(1, 0)}, // ConstantDataStorageBuffer in nonsemantic_clspvreflection
    {22,IR(33, 3),IR(56882, 20),IR(1, 0)}, // ConstantDataUniform in nonsemantic_clspvreflection
    {23,IR(33, 3),IR(9971, 15),IR(1, 0)}, // LiteralSampler in nonsemantic_clspvreflection
    {24,IR(296, 4),IR(56902, 30),IR(1, 0)}, // PropertyRequiredWorkgroupSize in nonsemantic_clspvreflection
    {25,IR(10, 1),IR(56932, 28),IR(1, 0)}, // SpecConstantSubgroupMaxSize in nonsemantic_clspvreflection
    {26,IR(605, 5),IR(56960, 28),IR(1, 0)}, // ArgumentPointerPushConstant in nonsemantic_clspvreflection
    {27,IR(569, 7),IR(56988, 23),IR(1, 0)}, // ArgumentPointerUniform in nonsemantic_clspvreflection
    {28,IR(33, 3),IR(57011, 35),IR(1, 0)}, // ProgramScopeVariablesStorageBuffer in nonsemantic_clspvreflection
    {29,IR(33, 3),IR(57046, 38),IR(1, 0)}, // ProgramScopeVariablePointerRelocation in nonsemantic_clspvreflection
    {30,IR(296, 4),IR(57084, 42),IR(1, 0)}, // ImageArgumentInfoChannelOrderPushConstant in nonsemantic_clspvreflection
    {31,IR(296, 4),IR(57126, 45),IR(1, 0)}, // ImageArgumentInfoChannelDataTypePushConstant in nonsemantic_clspvreflection
    {32,IR(547, 6),IR(57171, 37),IR(1, 0)}, // ImageArgumentInfoChannelOrderUniform in nonsemantic_clspvreflection
    {33,IR(547, 6),IR(57208, 40),IR(1, 0)}, // ImageArgumentInfoChannelDataTypeUniform in nonsemantic_clspvreflection
    {34,IR(605, 5),IR(57248, 27),IR(1, 0)}, // ArgumentStorageTexelBuffer in nonsemantic_clspvreflection
    {35,IR(605, 5),IR(57275, 27),IR(1, 0)}, // ArgumentUniformTexelBuffer in nonsemantic_clspvreflection
    {36,IR(33, 3),IR(57302, 32),IR(1, 0)}, // ConstantDataPointerPushConstant in nonsemantic_clspvreflection
    {37,IR(33, 3),IR(57334, 40),IR(1, 0)}, // ProgramScopeVariablePointerPushConstant in nonsemantic_clspvreflection
    {38,IR(375, 3),IR(57374, 11),IR(1, 0)}, // PrintfInfo in nonsemantic_clspvreflection
    {39,IR(33, 3),IR(57385, 26),IR(1, 0)}, // PrintfBufferStorageBuffer in nonsemantic_clspvreflection
    {40,IR(33, 3),IR(57411, 32),IR(1, 0)}, // PrintfBufferPointerPushConstant in nonsemantic_clspvreflection
    {41,IR(296, 4),IR(57443, 34),IR(1, 0)}, // NormalizedSamplerMaskPushConstant in nonsemantic_clspvreflection
    {42,IR(36, 2),IR(57477, 22),IR(1, 0)}, // WorkgroupVariableSize in nonsemantic_clspvreflection
    {1,IR(168, 2),IR(57499, 12),IR(1, 0)}, // DebugPrintf in nonsemantic_debugprintf
    {1,IR(36, 2),IR(57511, 11),IR(1, 0)}, // DebugGraph in nonsemantic_graph_debuginfo
    {2,IR(375, 3),IR(55699, 15),IR(1, 0)}, // DebugOperation in nonsemantic_graph_debuginfo
    {3,IR(960, 3),IR(57522, 12),IR(1, 0)}, // DebugTensor in nonsemantic_graph_debuginfo
    {0,IR(0, 0),IR(54901, 14),IR(1, 0)}, // DebugInfoNone in nonsemantic_shader_debuginfo
    {1,IR(296, 4),IR(54915, 21),IR(1, 0)}, // DebugCompilationUnit in nonsemantic_shader_debuginfo
    {2,IR(605, 5),IR(54988, 15),IR(1, 0)}, // DebugTypeBasic in nonsemantic_shader_debuginfo
    {3,IR(33, 3),IR(55037, 17),IR(1, 0)}, // DebugTypePointer in nonsemantic_shader_debuginfo
    {4,IR(36, 2),IR(55092, 19),IR(1, 0)}, // DebugTypeQualifier in nonsemantic_shader_debuginfo
    {5,IR(168, 2),IR(55111, 15),IR(1, 0)}, // DebugTypeArray in nonsemantic_shader_debuginfo
    {6,IR(36, 2),IR(55126, 16),IR(1, 0)}, // DebugTypeVector in nonsemantic_shader_debuginfo
    {7,IR(547, 6),IR(55142, 13),IR(1, 0)}, // DebugTypedef in nonsemantic_shader_debuginfo
    {8,IR(375, 3),IR(55155, 18),IR(1, 0)}, // DebugTypeFunction in nonsemantic_shader_debuginfo
    {9,IR(963, 9),IR(55173, 14),IR(1, 0)}, // DebugTypeEnum in nonsemantic_shader_debuginfo
    {10,IR(972, 10),IR(55225, 19),IR(1, 0)}, // DebugTypeComposite in nonsemantic_shader_debuginfo
    {11,IR(982, 9),IR(55244, 16),IR(1, 0)}, // DebugTypeMember in nonsemantic_shader_debuginfo
    {12,IR(296, 4),IR(55260, 21),IR(1, 0)}, // DebugTypeInheritance in nonsemantic_shader_debuginfo
    {13,IR(36, 2),IR(55281, 21),IR(1, 0)}, // DebugTypePtrToMember in nonsemantic_shader_debuginfo
    {14,IR(168, 2),IR(55302, 18),IR(1, 0)}, // DebugTypeTemplate in nonsemantic_shader_debuginfo
    {15,IR(547, 6),IR(55320, 27),IR(1, 0)}, // DebugTypeTemplateParameter in nonsemantic_shader_debuginfo
    {16,IR(699, 5),IR(55347, 35),IR(1, 0)}, // DebugTypeTemplateTemplateParameter in nonsemantic_shader_debuginfo
    {17,IR(991, 5),IR(55382, 31),IR(1, 0)}, // DebugTypeTemplateParameterPack in nonsemantic_shader_debuginfo
    {18,IR(837, 10),IR(55413, 20),IR(1, 0)}, // DebugGlobalVariable in nonsemantic_shader_debuginfo
    {19,IR(471, 8),IR(55433, 25),IR(1, 0)}, // DebugFunctionDeclaration in nonsemantic_shader_debuginfo
    {20,IR(837, 10),IR(55458, 14),IR(1, 0)}, // DebugFunction in nonsemantic_shader_debuginfo
    {21,IR(605, 5),IR(55472, 18),IR(1, 0)}, // DebugLexicalBlock in nonsemantic_shader_debuginfo
    {22,IR(33, 3),IR(55490, 31),IR(1, 0)}, // DebugLexicalBlockDiscriminator in nonsemantic_shader_debuginfo
    {23,IR(937, 2),IR(55521, 11),IR(1, 0)}, // DebugScope in nonsemantic_shader_debuginfo
    {24,IR(0, 0),IR(55532, 13),IR(1, 0)}, // DebugNoScope in nonsemantic_shader_debuginfo
    {25,IR(960, 3),IR(55545, 15),IR(1, 0)}, // DebugInlinedAt in nonsemantic_shader_debuginfo
    {26,IR(996, 8),IR(55602, 19),IR(1, 0)}, // DebugLocalVariable in nonsemantic_shader_debuginfo
    {27,IR(36, 2),IR(55621, 21),IR(1, 0)}, // DebugInlinedVariable in nonsemantic_shader_debuginfo
    {28,IR(1004, 4),IR(55642, 13),IR(1, 0)}, // DebugDeclare in nonsemantic_shader_debuginfo
    {29,IR(1004, 4),IR(55655, 11),IR(1, 0)}, // DebugValue in nonsemantic_shader_debuginfo
    {30,IR(168, 2),IR(55699, 15),IR(1, 0)}, // DebugOperation in nonsemantic_shader_debuginfo
    {31,IR(766, 1),IR(55714, 16),IR(1, 0)}, // DebugExpression in nonsemantic_shader_debuginfo
    {32,IR(592, 4),IR(55730, 14),IR(1, 0)}, // DebugMacroDef in nonsemantic_shader_debuginfo
    {33,IR(33, 3),IR(55744, 16),IR(1, 0)}, // DebugMacroUndef in nonsemantic_shader_debuginfo
    {34,IR(528, 7),IR(57534, 20),IR(1, 0)}, // DebugImportedEntity in nonsemantic_shader_debuginfo
    {35,IR(937, 2),IR(57554, 12),IR(1, 0)}, // DebugSource in nonsemantic_shader_debuginfo
    {101,IR(36, 2),IR(57566, 24),IR(1, 0)}, // DebugFunctionDefinition in nonsemantic_shader_debuginfo
    {102,IR(10, 1),IR(57590, 21),IR(1, 0)}, // DebugSourceContinued in nonsemantic_shader_debuginfo
    {103,IR(699, 5),IR(57611, 10),IR(1, 0)}, // DebugLine in nonsemantic_shader_debuginfo
    {104,IR(0, 0),IR(57621, 12),IR(1, 0)}, // DebugNoLine in nonsemantic_shader_debuginfo
    {105,IR(36, 2),IR(57633, 21),IR(1, 0)}, // DebugBuildIdentifier in nonsemantic_shader_debuginfo
    {106,IR(10, 1),IR(57654, 17),IR(1, 0)}, // DebugStoragePath in nonsemantic_shader_debuginfo
    {107,IR(605, 5),IR(57671, 16),IR(1, 0)}, // DebugEntryPoint in nonsemantic_shader_debuginfo
    {108,IR(33, 3),IR(57687, 16),IR(1, 0)}, // DebugTypeMatrix in nonsemantic_shader_debuginfo
    {109,IR(36, 2),IR(57703, 21),IR(1, 0)}, // DebugTypeVectorIdEXT in nonsemantic_shader_debuginfo
    {110,IR(699, 5),IR(57724, 30),IR(1, 0)}, // DebugTypeCooperativeMatrixKHR in nonsemantic_shader_debuginfo
    {1,IR(789, 9),IR(57754, 14),IR(1, 0)}, // Configuration in nonsemantic_vkspreflection
    {2,IR(10, 1),IR(57768, 13),IR(1, 0)}, // StartCounter in nonsemantic_vkspreflection
    {3,IR(10, 1),IR(57781, 12),IR(1, 0)}, // StopCounter in nonsemantic_vkspreflection
    {4,IR(296, 4),IR(57793, 14),IR(1, 0)}, // PushConstants in nonsemantic_vkspreflection
    {5,IR(33, 3),IR(57807, 23),IR(1, 0)}, // SpecializationMapEntry in nonsemantic_vkspreflection
    {6,IR(1008, 15),IR(57830, 20),IR(1, 0)}, // DescriptorSetBuffer in nonsemantic_vkspreflection
    {7,IR(1023, 33),IR(57850, 19),IR(1, 0)}, // DescriptorSetImage in nonsemantic_vkspreflection
    {8,IR(1056, 19),IR(57869, 21),IR(1, 0)}, // DescriptorSetSampler in nonsemantic_vkspreflection
    {0,IR(0, 0),IR(54901, 14),IR(1, 0)}, // DebugInfoNone in opencl_debuginfo_100
    {1,IR(1075, 4),IR(54915, 21),IR(1, 0)}, // DebugCompilationUnit in opencl_debuginfo_100
    {2,IR(1079, 3),IR(54988, 15),IR(1, 0)}, // DebugTypeBasic in opencl_debuginfo_100
    {3,IR(1082, 3),IR(55037, 17),IR(1, 0)}, // DebugTypePointer in opencl_debuginfo_100
    {4,IR(1085, 2),IR(55092, 19),IR(1, 0)}, // DebugTypeQualifier in opencl_debuginfo_100
    {5,IR(168, 2),IR(55111, 15),IR(1, 0)}, // DebugTypeArray in opencl_debuginfo_100
    {6,IR(261, 2),IR(55126, 16),IR(1, 0)}, // DebugTypeVector in opencl_debuginfo_100
    {7,IR(855, 6),IR(55142, 13),IR(1, 0)}, // DebugTypedef in opencl_debuginfo_100
    {8,IR(1087, 3),IR(55155, 18),IR(1, 0)}, // DebugTypeFunction in opencl_debuginfo_100
    {9,IR(1090, 9),IR(55173, 14),IR(1, 0)}, // DebugTypeEnum in opencl_debuginfo_100
    {10,IR(1099, 10),IR(55225, 19),IR(1, 0)}, // DebugTypeComposite in opencl_debuginfo_100
    {11,IR(1109, 10),IR(55244, 16),IR(1, 0)}, // DebugTypeMember in opencl_debuginfo_100
    {12,IR(1119, 5),IR(55260, 21),IR(1, 0)}, // DebugTypeInheritance in opencl_debuginfo_100
    {13,IR(36, 2),IR(55281, 21),IR(1, 0)}, // DebugTypePtrToMember in opencl_debuginfo_100
    {14,IR(168, 2),IR(55302, 18),IR(1, 0)}, // DebugTypeTemplate in opencl_debuginfo_100
    {15,IR(894, 6),IR(55320, 27),IR(1, 0)}, // DebugTypeTemplateParameter in opencl_debuginfo_100
    {16,IR(900, 5),IR(55347, 35),IR(1, 0)}, // DebugTypeTemplateTemplateParameter in opencl_debuginfo_100
    {17,IR(905, 5),IR(55382, 31),IR(1, 0)}, // DebugTypeTemplateParameterPack in opencl_debuginfo_100
    {18,IR(1109, 10),IR(55413, 20),IR(1, 0)}, // DebugGlobalVariable in opencl_debuginfo_100
    {19,IR(1124, 8),IR(55433, 25),IR(1, 0)}, // DebugFunctionDeclaration in opencl_debuginfo_100
    {20,IR(1132, 11),IR(55458, 14),IR(1, 0)}, // DebugFunction in opencl_debuginfo_100
    {21,IR(929, 5),IR(55472, 18),IR(1, 0)}, // DebugLexicalBlock in opencl_debuginfo_100
    {22,IR(934, 3),IR(55490, 31),IR(1, 0)}, // DebugLexicalBlockDiscriminator in opencl_debuginfo_100
    {23,IR(937, 2),IR(55521, 11),IR(1, 0)}, // DebugScope in opencl_debuginfo_100
    {24,IR(0, 0),IR(55532, 13),IR(1, 0)}, // DebugNoScope in opencl_debuginfo_100
    {25,IR(939, 3),IR(55545, 15),IR(1, 0)}, // DebugInlinedAt in opencl_debuginfo_100
    {26,IR(1143, 8),IR(55602, 19),IR(1, 0)}, // DebugLocalVariable in opencl_debuginfo_100
    {27,IR(36, 2),IR(55621, 21),IR(1, 0)}, // DebugInlinedVariable in opencl_debuginfo_100
    {28,IR(33, 3),IR(55642, 13),IR(1, 0)}, // DebugDeclare in opencl_debuginfo_100
    {29,IR(1004, 4),IR(55655, 11),IR(1, 0)}, // DebugValue in opencl_debuginfo_100
    {30,IR(1151, 2),IR(55699, 15),IR(1, 0)}, // DebugOperation in opencl_debuginfo_100
    {31,IR(766, 1),IR(55714, 16),IR(1, 0)}, // DebugExpression in opencl_debuginfo_100
    {32,IR(951, 4),IR(55730, 14),IR(1, 0)}, // DebugMacroDef in opencl_debuginfo_100
    {33,IR(934, 3),IR(55744, 16),IR(1, 0)}, // DebugMacroUndef in opencl_debuginfo_100
    {34,IR(1153, 7),IR(57534, 20),IR(1, 0)}, // DebugImportedEntity in opencl_debuginfo_100
    {35,IR(937, 2),IR(57554, 12),IR(1, 0)}, // DebugSource in opencl_debuginfo_100
    {36,IR(1160, 8),IR(58190, 17),IR(1, 0)}, // DebugModuleINTEL in opencl_debuginfo_100
    {0,IR(10, 1),IR(58207, 5),IR(1, 0)}, // acos in opencl_std_100
    {1,IR(10, 1),IR(58212, 6),IR(1, 0)}, // acosh in opencl_std_100
    {2,IR(10, 1),IR(58218, 7),IR(1, 0)}, // acospi in opencl_std_100
    {3,IR(10, 1),IR(58225, 5),IR(1, 0)}, // asin in opencl_std_100
    {4,IR(10, 1),IR(58230, 6),IR(1, 0)}, // asinh in opencl_std_100
    {5,IR(10, 1),IR(58236, 7),IR(1, 0)}, // asinpi in opencl_std_100
    {6,IR(10, 1),IR(58243, 5),IR(1, 0)}, // atan in opencl_std_100
    {7,IR(36, 2),IR(58248, 6),IR(1, 0)}, // atan2 in opencl_std_100
    {8,IR(10, 1),IR(58254, 6),IR(1, 0)}, // atanh in opencl_std_100
    {9,IR(10, 1),IR(58260, 7),IR(1, 0)}, // atanpi in opencl_std_100
    {10,IR(36, 2),IR(58267, 8),IR(1, 0)}, // atan2pi in opencl_std_100
    {11,IR(10, 1),IR(58275, 5),IR(1, 0)}, // cbrt in opencl_std_100
    {12,IR(10, 1),IR(58280, 5),IR(1, 0)}, // ceil in opencl_std_100
    {13,IR(36, 2),IR(58285, 9),IR(1, 0)}, // copysign in opencl_std_100
    {14,IR(10, 1),IR(58294, 4),IR(1, 0)}, // cos in opencl_std_100
    {15,IR(10, 1),IR(58298, 5),IR(1, 0)}, // cosh in opencl_std_100
    {16,IR(10, 1),IR(58303, 6),IR(1, 0)}, // cospi in opencl_std_100
    {17,IR(10, 1),IR(58309, 5),IR(1, 0)}, // erfc in opencl_std_100
    {18,IR(10, 1),IR(58314, 4),IR(1, 0)}, // erf in opencl_std_100
    {19,IR(10, 1),IR(58318, 4),IR(1, 0)}, // exp in opencl_std_100
    {20,IR(10, 1),IR(58322, 5),IR(1, 0)}, // exp2 in opencl_std_100
    {21,IR(10, 1),IR(58327, 6),IR(1, 0)}, // exp10 in opencl_std_100
    {22,IR(10, 1),IR(58333, 6),IR(1, 0)}, // expm1 in opencl_std_100
    {23,IR(10, 1),IR(58339, 5),IR(1, 0)}, // fabs in opencl_std_100
    {24,IR(36, 2),IR(58344, 5),IR(1, 0)}, // fdim in opencl_std_100
    {25,IR(10, 1),IR(58349, 6),IR(1, 0)}, // floor in opencl_std_100
    {26,IR(33, 3),IR(58355, 4),IR(1, 0)}, // fma in opencl_std_100
    {27,IR(36, 2),IR(58359, 5),IR(1, 0)}, // fmax in opencl_std_100
    {28,IR(36, 2),IR(58364, 5),IR(1, 0)}, // fmin in opencl_std_100
    {29,IR(36, 2),IR(58369, 5),IR(1, 0)}, // fmod in opencl_std_100
    {30,IR(36, 2),IR(58374, 6),IR(1, 0)}, // fract in opencl_std_100
    {31,IR(36, 2),IR(58380, 6),IR(1, 0)}, // frexp in opencl_std_100
    {32,IR(36, 2),IR(58386, 6),IR(1, 0)}, // hypot in opencl_std_100
    {33,IR(10, 1),IR(58392, 6),IR(1, 0)}, // ilogb in opencl_std_100
    {34,IR(36, 2),IR(58398, 6),IR(1, 0)}, // ldexp in opencl_std_100
    {35,IR(10, 1),IR(58404, 7),IR(1, 0)}, // lgamma in opencl_std_100
    {36,IR(36, 2),IR(58411, 9),IR(1, 0)}, // lgamma_r in opencl_std_100
    {37,IR(10, 1),IR(58420, 4),IR(1, 0)}, // log in opencl_std_100
    {38,IR(10, 1),IR(58424, 5),IR(1, 0)}, // log2 in opencl_std_100
    {39,IR(10, 1),IR(58429, 6),IR(1, 0)}, // log10 in opencl_std_100
    {40,IR(10, 1),IR(58435, 6),IR(1, 0)}, // log1p in opencl_std_100
    {41,IR(10, 1),IR(58441, 5),IR(1, 0)}, // logb in opencl_std_100
    {42,IR(33, 3),IR(58446, 4),IR(1, 0)}, // mad in opencl_std_100
    {43,IR(36, 2),IR(58450, 7),IR(1, 0)}, // maxmag in opencl_std_100
    {44,IR(36, 2),IR(58457, 7),IR(1, 0)}, // minmag in opencl_std_100
    {45,IR(36, 2),IR(58464, 5),IR(1, 0)}, // modf in opencl_std_100
    {46,IR(10, 1),IR(58469, 4),IR(1, 0)}, // nan in opencl_std_100
    {47,IR(36, 2),IR(58473, 10),IR(1, 0)}, // nextafter in opencl_std_100
    {48,IR(36, 2),IR(58483, 4),IR(1, 0)}, // pow in opencl_std_100
    {49,IR(36, 2),IR(58487, 5),IR(1, 0)}, // pown in opencl_std_100
    {50,IR(36, 2),IR(58492, 5),IR(1, 0)}, // powr in opencl_std_100
    {51,IR(36, 2),IR(58497, 10),IR(1, 0)}, // remainder in opencl_std_100
    {52,IR(33, 3),IR(58507, 7),IR(1, 0)}, // remquo in opencl_std_100
    {53,IR(10, 1),IR(58514, 5),IR(1, 0)}, // rint in opencl_std_100
    {54,IR(36, 2),IR(58519, 6),IR(1, 0)}, // rootn in opencl_std_100
    {55,IR(10, 1),IR(58525, 6),IR(1, 0)}, // round in opencl_std_100
    {56,IR(10, 1),IR(58531, 6),IR(1, 0)}, // rsqrt in opencl_std_100
    {57,IR(10, 1),IR(58537, 4),IR(1, 0)}, // sin in opencl_std_100
    {58,IR(36, 2),IR(58541, 7),IR(1, 0)}, // sincos in opencl_std_100
    {59,IR(10, 1),IR(58548, 5),IR(1, 0)}, // sinh in opencl_std_100
    {60,IR(10, 1),IR(58553, 6),IR(1, 0)}, // sinpi in opencl_std_100
    {61,IR(10, 1),IR(58559, 5),IR(1, 0)}, // sqrt in opencl_std_100
    {62,IR(10, 1),IR(58564, 4),IR(1, 0)}, // tan in opencl_std_100
    {63,IR(10, 1),IR(58568, 5),IR(1, 0)}, // tanh in opencl_std_100
    {64,IR(10, 1),IR(58573, 6),IR(1, 0)}, // tanpi in opencl_std_100
    {65,IR(10, 1),IR(58579, 7),IR(1, 0)}, // tgamma in opencl_std_100
    {66,IR(10, 1),IR(58586, 6),IR(1, 0)}, // trunc in opencl_std_100
    {67,IR(10, 1),IR(58592, 9),IR(1, 0)}, // half_cos in opencl_std_100
    {68,IR(36, 2),IR(58601, 12),IR(1, 0)}, // half_divide in opencl_std_100
    {69,IR(10, 1),IR(58613, 9),IR(1, 0)}, // half_exp in opencl_std_100
    {70,IR(10, 1),IR(58622, 10),IR(1, 0)}, // half_exp2 in opencl_std_100
    {71,IR(10, 1),IR(58632, 11),IR(1, 0)}, // half_exp10 in opencl_std_100
    {72,IR(10, 1),IR(58643, 9),IR(1, 0)}, // half_log in opencl_std_100
    {73,IR(10, 1),IR(58652, 10),IR(1, 0)}, // half_log2 in opencl_std_100
    {74,IR(10, 1),IR(58662, 11),IR(1, 0)}, // half_log10 in opencl_std_100
    {75,IR(36, 2),IR(58673, 10),IR(1, 0)}, // half_powr in opencl_std_100
    {76,IR(10, 1),IR(58683, 11),IR(1, 0)}, // half_recip in opencl_std_100
    {77,IR(10, 1),IR(58694, 11),IR(1, 0)}, // half_rsqrt in opencl_std_100
    {78,IR(10, 1),IR(58705, 9),IR(1, 0)}, // half_sin in opencl_std_100
    {79,IR(10, 1),IR(58714, 10),IR(1, 0)}, // half_sqrt in opencl_std_100
    {80,IR(10, 1),IR(58724, 9),IR(1, 0)}, // half_tan in opencl_std_100
    {81,IR(10, 1),IR(58733, 11),IR(1, 0)}, // native_cos in opencl_std_100
    {82,IR(36, 2),IR(58744, 14),IR(1, 0)}, // native_divide in opencl_std_100
    {83,IR(10, 1),IR(58758, 11),IR(1, 0)}, // native_exp in opencl_std_100
    {84,IR(10, 1),IR(58769, 12),IR(1, 0)}, // native_exp2 in opencl_std_100
    {85,IR(10, 1),IR(58781, 13),IR(1, 0)}, // native_exp10 in opencl_std_100
    {86,IR(10, 1),IR(58794, 11),IR(1, 0)}, // native_log in opencl_std_100
    {87,IR(10, 1),IR(58805, 12),IR(1, 0)}, // native_log2 in opencl_std_100
    {88,IR(10, 1),IR(58817, 13),IR(1, 0)}, // native_log10 in opencl_std_100
    {89,IR(36, 2),IR(58830, 12),IR(1, 0)}, // native_powr in opencl_std_100
    {90,IR(10, 1),IR(58842, 13),IR(1, 0)}, // native_recip in opencl_std_100
    {91,IR(10, 1),IR(58855, 13),IR(1, 0)}, // native_rsqrt in opencl_std_100
    {92,IR(10, 1),IR(58868, 11),IR(1, 0)}, // native_sin in opencl_std_100
    {93,IR(10, 1),IR(58879, 12),IR(1, 0)}, // native_sqrt in opencl_std_100
    {94,IR(10, 1),IR(58891, 11),IR(1, 0)}, // native_tan in opencl_std_100
    {95,IR(33, 3),IR(58902, 7),IR(1, 0)}, // fclamp in opencl_std_100
    {96,IR(10, 1),IR(58909, 8),IR(1, 0)}, // degrees in opencl_std_100
    {97,IR(36, 2),IR(58917, 12),IR(1, 0)}, // fmax_common in opencl_std_100
    {98,IR(36, 2),IR(58929, 12),IR(1, 0)}, // fmin_common in opencl_std_100
    {99,IR(33, 3),IR(58941, 4),IR(1, 0)}, // mix in opencl_std_100
    {100,IR(10, 1),IR(58945, 8),IR(1, 0)}, // radians in opencl_std_100
    {101,IR(36, 2),IR(58953, 5),IR(1, 0)}, // step in opencl_std_100
    {102,IR(33, 3),IR(58958, 11),IR(1, 0)}, // smoothstep in opencl_std_100
    {103,IR(10, 1),IR(58969, 5),IR(1, 0)}, // sign in opencl_std_100
    {104,IR(36, 2),IR(58974, 6),IR(1, 0)}, // cross in opencl_std_100
    {105,IR(36, 2),IR(58980, 9),IR(1, 0)}, // distance in opencl_std_100
    {106,IR(10, 1),IR(58989, 7),IR(1, 0)}, // length in opencl_std_100
    {107,IR(10, 1),IR(58996, 10),IR(1, 0)}, // normalize in opencl_std_100
    {108,IR(36, 2),IR(59006, 14),IR(1, 0)}, // fast_distance in opencl_std_100
    {109,IR(10, 1),IR(59020, 12),IR(1, 0)}, // fast_length in opencl_std_100
    {110,IR(10, 1),IR(59032, 15),IR(1, 0)}, // fast_normalize in opencl_std_100
    {141,IR(10, 1),IR(59047, 6),IR(1, 0)}, // s_abs in opencl_std_100
    {142,IR(36, 2),IR(59053, 11),IR(1, 0)}, // s_abs_diff in opencl_std_100
    {143,IR(36, 2),IR(59064, 10),IR(1, 0)}, // s_add_sat in opencl_std_100
    {144,IR(36, 2),IR(59074, 10),IR(1, 0)}, // u_add_sat in opencl_std_100
    {145,IR(36, 2),IR(59084, 7),IR(1, 0)}, // s_hadd in opencl_std_100
    {146,IR(36, 2),IR(59091, 7),IR(1, 0)}, // u_hadd in opencl_std_100
    {147,IR(36, 2),IR(59098, 8),IR(1, 0)}, // s_rhadd in opencl_std_100
    {148,IR(36, 2),IR(59106, 8),IR(1, 0)}, // u_rhadd in opencl_std_100
    {149,IR(33, 3),IR(59114, 8),IR(1, 0)}, // s_clamp in opencl_std_100
    {150,IR(33, 3),IR(59122, 8),IR(1, 0)}, // u_clamp in opencl_std_100
    {151,IR(10, 1),IR(59130, 4),IR(1, 0)}, // clz in opencl_std_100
    {152,IR(10, 1),IR(59134, 4),IR(1, 0)}, // ctz in opencl_std_100
    {153,IR(33, 3),IR(59138, 9),IR(1, 0)}, // s_mad_hi in opencl_std_100
    {154,IR(33, 3),IR(59147, 10),IR(1, 0)}, // u_mad_sat in opencl_std_100
    {155,IR(33, 3),IR(59157, 10),IR(1, 0)}, // s_mad_sat in opencl_std_100
    {156,IR(36, 2),IR(59167, 6),IR(1, 0)}, // s_max in opencl_std_100
    {157,IR(36, 2),IR(59173, 6),IR(1, 0)}, // u_max in opencl_std_100
    {158,IR(36, 2),IR(59179, 6),IR(1, 0)}, // s_min in opencl_std_100
    {159,IR(36, 2),IR(59185, 6),IR(1, 0)}, // u_min in opencl_std_100
    {160,IR(36, 2),IR(59191, 9),IR(1, 0)}, // s_mul_hi in opencl_std_100
    {161,IR(36, 2),IR(59200, 7),IR(1, 0)}, // rotate in opencl_std_100
    {162,IR(36, 2),IR(59207, 10),IR(1, 0)}, // s_sub_sat in opencl_std_100
    {163,IR(36, 2),IR(59217, 10),IR(1, 0)}, // u_sub_sat in opencl_std_100
    {164,IR(36, 2),IR(59227, 11),IR(1, 0)}, // u_upsample in opencl_std_100
    {165,IR(36, 2),IR(59238, 11),IR(1, 0)}, // s_upsample in opencl_std_100
    {166,IR(10, 1),IR(59249, 9),IR(1, 0)}, // popcount in opencl_std_100
    {167,IR(33, 3),IR(59258, 8),IR(1, 0)}, // s_mad24 in opencl_std_100
    {168,IR(33, 3),IR(59266, 8),IR(1, 0)}, // u_mad24 in opencl_std_100
    {169,IR(36, 2),IR(59274, 8),IR(1, 0)}, // s_mul24 in opencl_std_100
    {170,IR(36, 2),IR(59282, 8),IR(1, 0)}, // u_mul24 in opencl_std_100
    {171,IR(1168, 3),IR(59290, 7),IR(1, 0)}, // vloadn in opencl_std_100
    {172,IR(33, 3),IR(59297, 8),IR(1, 0)}, // vstoren in opencl_std_100
    {173,IR(36, 2),IR(59305, 11),IR(1, 0)}, // vload_half in opencl_std_100
    {174,IR(1168, 3),IR(59316, 12),IR(1, 0)}, // vload_halfn in opencl_std_100
    {175,IR(33, 3),IR(59328, 12),IR(1, 0)}, // vstore_half in opencl_std_100
    {176,IR(1171, 4),IR(59340, 14),IR(1, 0)}, // vstore_half_r in opencl_std_100
    {177,IR(33, 3),IR(59354, 13),IR(1, 0)}, // vstore_halfn in opencl_std_100
    {178,IR(1171, 4),IR(59367, 15),IR(1, 0)}, // vstore_halfn_r in opencl_std_100
    {179,IR(1168, 3),IR(59382, 13),IR(1, 0)}, // vloada_halfn in opencl_std_100
    {180,IR(33, 3),IR(59395, 14),IR(1, 0)}, // vstorea_halfn in opencl_std_100
    {181,IR(1171, 4),IR(59409, 16),IR(1, 0)}, // vstorea_halfn_r in opencl_std_100
    {182,IR(36, 2),IR(59425, 8),IR(1, 0)}, // shuffle in opencl_std_100
    {183,IR(33, 3),IR(59433, 9),IR(1, 0)}, // shuffle2 in opencl_std_100
    {184,IR(168, 2),IR(59442, 7),IR(1, 0)}, // printf in opencl_std_100
    {185,IR(36, 2),IR(59449, 9),IR(1, 0)}, // prefetch in opencl_std_100
    {186,IR(33, 3),IR(59458, 10),IR(1, 0)}, // bitselect in opencl_std_100
    {187,IR(33, 3),IR(59468, 7),IR(1, 0)}, // select in opencl_std_100
    {201,IR(10, 1),IR(59475, 6),IR(1, 0)}, // u_abs in opencl_std_100
    {202,IR(36, 2),IR(59481, 11),IR(1, 0)}, // u_abs_diff in opencl_std_100
    {203,IR(36, 2),IR(59492, 9),IR(1, 0)}, // u_mul_hi in opencl_std_100
    {204,IR(33, 3),IR(59501, 9),IR(1, 0)}, // u_mad_hi in opencl_std_100
    {1,IR(10, 1),IR(59510, 17),IR(1, 0)}, // CubeFaceIndexAMD in spv_amd_gcn_shader
    {2,IR(10, 1),IR(59527, 17),IR(1, 0)}, // CubeFaceCoordAMD in spv_amd_gcn_shader
    {3,IR(0, 0),IR(59544, 8),IR(1, 0)}, // TimeAMD in spv_amd_gcn_shader
    {1,IR(36, 2),IR(59552, 22),IR(1, 0)}, // SwizzleInvocationsAMD in spv_amd_shader_ballot
    {2,IR(36, 2),IR(59574, 28),IR(1, 0)}, // SwizzleInvocationsMaskedAMD in spv_amd_shader_ballot
    {3,IR(33, 3),IR(59602, 19),IR(1, 0)}, // WriteInvocationAMD in spv_amd_shader_ballot
    {4,IR(10, 1),IR(59621, 9),IR(1, 0)}, // MbcntAMD in spv_amd_shader_ballot
    {1,IR(36, 2),IR(59630, 23),IR(1, 0)}, // InterpolateAtVertexAMD in spv_amd_shader_explicit_vertex_parameter
    {1,IR(33, 3),IR(59653, 9),IR(1, 0)}, // FMin3AMD in spv_amd_shader_trinary_minmax
    {2,IR(33, 3),IR(59662, 9),IR(1, 0)}, // UMin3AMD in spv_amd_shader_trinary_minmax
    {3,IR(33, 3),IR(59671, 9),IR(1, 0)}, // SMin3AMD in spv_amd_shader_trinary_minmax
    {4,IR(33, 3),IR(59680, 9),IR(1, 0)}, // FMax3AMD in spv_amd_shader_trinary_minmax
    {5,IR(33, 3),IR(59689, 9),IR(1, 0)}, // UMax3AMD in spv_amd_shader_trinary_minmax
    {6,IR(33, 3),IR(59698, 9),IR(1, 0)}, // SMax3AMD in spv_amd_shader_trinary_minmax
    {7,IR(33, 3),IR(59707, 9),IR(1, 0)}, // FMid3AMD in spv_amd_shader_trinary_minmax
    {8,IR(33, 3),IR(59716, 9),IR(1, 0)}, // UMid3AMD in spv_amd_shader_trinary_minmax
    {9,IR(33, 3),IR(59725, 9),IR(1, 0)}, // SMid3AMD in spv_amd_shader_trinary_minmax
    {0,IR(33, 3),IR(59734, 7),IR(1, 0)}, // ARGMAX in tosa_001000_1
    {1,IR(528, 7),IR(59741, 11),IR(1, 0)}, // AVG_POOL2D in tosa_001000_1
    {2,IR(779, 10),IR(59752, 7),IR(1, 0)}, // CONV2D in tosa_001000_1
    {3,IR(779, 10),IR(59759, 7),IR(1, 0)}, // CONV3D in tosa_001000_1
    {4,IR(779, 10),IR(59766, 17),IR(1, 0)}, // DEPTHWISE_CONV2D in tosa_001000_1
    {5,IR(296, 4),IR(59783, 6),IR(1, 0)}, // FFT2D in tosa_001000_1
    {6,IR(296, 4),IR(59789, 7),IR(1, 0)}, // MATMUL in tosa_001000_1
    {7,IR(699, 5),IR(59796, 11),IR(1, 0)}, // MAX_POOL2D in tosa_001000_1
    {8,IR(36, 2),IR(59807, 7),IR(1, 0)}, // RFFT2D in tosa_001000_1
    {9,IR(789, 9),IR(59814, 17),IR(1, 0)}, // TRANSPOSE_CONV2D in tosa_001000_1
    {10,IR(296, 4),IR(59831, 6),IR(1, 0)}, // CLAMP in tosa_001000_1
    {11,IR(10, 1),IR(59837, 4),IR(1, 0)}, // ERF in tosa_001000_1
    {12,IR(10, 1),IR(59841, 8),IR(1, 0)}, // SIGMOID in tosa_001000_1
    {13,IR(10, 1),IR(59849, 5),IR(1, 0)}, // TANH in tosa_001000_1
    {14,IR(36, 2),IR(59854, 4),IR(1, 0)}, // ADD in tosa_001000_1
    {15,IR(33, 3),IR(59858, 23),IR(1, 0)}, // ARITHMETIC_RIGHT_SHIFT in tosa_001000_1
    {16,IR(36, 2),IR(59881, 12),IR(1, 0)}, // BITWISE_AND in tosa_001000_1
    {17,IR(36, 2),IR(59893, 11),IR(1, 0)}, // BITWISE_OR in tosa_001000_1
    {18,IR(36, 2),IR(59904, 12),IR(1, 0)}, // BITWISE_XOR in tosa_001000_1
    {19,IR(36, 2),IR(59916, 7),IR(1, 0)}, // INTDIV in tosa_001000_1
    {20,IR(36, 2),IR(59923, 12),IR(1, 0)}, // LOGICAL_AND in tosa_001000_1
    {21,IR(36, 2),IR(59935, 19),IR(1, 0)}, // LOGICAL_LEFT_SHIFT in tosa_001000_1
    {22,IR(36, 2),IR(59954, 20),IR(1, 0)}, // LOGICAL_RIGHT_SHIFT in tosa_001000_1
    {23,IR(36, 2),IR(59974, 11),IR(1, 0)}, // LOGICAL_OR in tosa_001000_1
    {24,IR(36, 2),IR(59985, 12),IR(1, 0)}, // LOGICAL_XOR in tosa_001000_1
    {25,IR(33, 3),IR(59997, 8),IR(1, 0)}, // MAXIMUM in tosa_001000_1
    {26,IR(33, 3),IR(60005, 8),IR(1, 0)}, // MINIMUM in tosa_001000_1
    {27,IR(33, 3),IR(60013, 4),IR(1, 0)}, // MUL in tosa_001000_1
    {28,IR(36, 2),IR(60017, 4),IR(1, 0)}, // POW in tosa_001000_1
    {29,IR(36, 2),IR(60021, 4),IR(1, 0)}, // SUB in tosa_001000_1
    {30,IR(36, 2),IR(60025, 6),IR(1, 0)}, // TABLE in tosa_001000_1
    {31,IR(10, 1),IR(60031, 4),IR(1, 0)}, // ABS in tosa_001000_1
    {32,IR(10, 1),IR(60035, 12),IR(1, 0)}, // BITWISE_NOT in tosa_001000_1
    {33,IR(10, 1),IR(60047, 5),IR(1, 0)}, // CEIL in tosa_001000_1
    {34,IR(10, 1),IR(60052, 4),IR(1, 0)}, // CLZ in tosa_001000_1
    {35,IR(10, 1),IR(60056, 4),IR(1, 0)}, // COS in tosa_001000_1
    {36,IR(10, 1),IR(60060, 4),IR(1, 0)}, // EXP in tosa_001000_1
    {37,IR(10, 1),IR(60064, 6),IR(1, 0)}, // FLOOR in tosa_001000_1
    {38,IR(10, 1),IR(60070, 4),IR(1, 0)}, // LOG in tosa_001000_1
    {39,IR(10, 1),IR(60074, 12),IR(1, 0)}, // LOGICAL_NOT in tosa_001000_1
    {40,IR(33, 3),IR(60086, 7),IR(1, 0)}, // NEGATE in tosa_001000_1
    {41,IR(10, 1),IR(60093, 11),IR(1, 0)}, // RECIPROCAL in tosa_001000_1
    {42,IR(10, 1),IR(60104, 6),IR(1, 0)}, // RSQRT in tosa_001000_1
    {43,IR(10, 1),IR(60110, 4),IR(1, 0)}, // SIN in tosa_001000_1
    {44,IR(33, 3),IR(60114, 7),IR(1, 0)}, // SELECT in tosa_001000_1
    {45,IR(36, 2),IR(60121, 6),IR(1, 0)}, // EQUAL in tosa_001000_1
    {46,IR(36, 2),IR(60127, 8),IR(1, 0)}, // GREATER in tosa_001000_1
    {47,IR(36, 2),IR(60135, 14),IR(1, 0)}, // GREATER_EQUAL in tosa_001000_1
    {48,IR(36, 2),IR(60149, 11),IR(1, 0)}, // REDUCE_ALL in tosa_001000_1
    {49,IR(36, 2),IR(60160, 11),IR(1, 0)}, // REDUCE_ANY in tosa_001000_1
    {50,IR(33, 3),IR(60171, 11),IR(1, 0)}, // REDUCE_MAX in tosa_001000_1
    {51,IR(33, 3),IR(60182, 11),IR(1, 0)}, // REDUCE_MIN in tosa_001000_1
    {52,IR(36, 2),IR(60193, 15),IR(1, 0)}, // REDUCE_PRODUCT in tosa_001000_1
    {53,IR(36, 2),IR(60208, 11),IR(1, 0)}, // REDUCE_SUM in tosa_001000_1
    {54,IR(168, 2),IR(60219, 7),IR(1, 0)}, // CONCAT in tosa_001000_1
    {55,IR(33, 3),IR(60226, 4),IR(1, 0)}, // PAD in tosa_001000_1
    {56,IR(36, 2),IR(60230, 8),IR(1, 0)}, // RESHAPE in tosa_001000_1
    {57,IR(36, 2),IR(60238, 8),IR(1, 0)}, // REVERSE in tosa_001000_1
    {58,IR(33, 3),IR(60246, 6),IR(1, 0)}, // SLICE in tosa_001000_1
    {59,IR(36, 2),IR(60252, 5),IR(1, 0)}, // TILE in tosa_001000_1
    {60,IR(36, 2),IR(60257, 10),IR(1, 0)}, // TRANSPOSE in tosa_001000_1
    {61,IR(36, 2),IR(60267, 7),IR(1, 0)}, // GATHER in tosa_001000_1
    {62,IR(33, 3),IR(60274, 8),IR(1, 0)}, // SCATTER in tosa_001000_1
    {63,IR(699, 5),IR(60282, 7),IR(1, 0)}, // RESIZE in tosa_001000_1
    {64,IR(10, 1),IR(60289, 5),IR(1, 0)}, // CAST in tosa_001000_1
    {65,IR(779, 10),IR(60294, 8),IR(1, 0)}, // RESCALE in tosa_001000_1
}};

IndexRange ExtInstByValueRangeForKind(spv_ext_inst_type_t type) {
  switch(type) {
    case SPV_EXT_INST_TYPE_ARM_EXPERIMENTAL_ML_OPERATIONS: return IR(0, 1);
    case SPV_EXT_INST_TYPE_ARM_MOTION_ENGINE_100: return IR(1, 3);
    case SPV_EXT_INST_TYPE_DEBUGINFO: return IR(4, 34);
    case SPV_EXT_INST_TYPE_GLSL_STD_450: return IR(38, 81);
    case SPV_EXT_INST_TYPE_NONSEMANTIC_CLSPVREFLECTION: return IR(119, 42);
    case SPV_EXT_INST_TYPE_NONSEMANTIC_DEBUGPRINTF: return IR(161, 1);
    case SPV_EXT_INST_TYPE_NONSEMANTIC_GRAPH_DEBUGINFO: return IR(162, 3);
    case SPV_EXT_INST_TYPE_NONSEMANTIC_SHADER_DEBUGINFO_100: return IR(165, 46);
    case SPV_EXT_INST_TYPE_NONSEMANTIC_VKSPREFLECTION: return IR(211, 8);
    case SPV_EXT_INST_TYPE_OPENCL_DEBUGINFO_100: return IR(219, 37);
    case SPV_EXT_INST_TYPE_OPENCL_STD: return IR(256, 162);
    case SPV_EXT_INST_TYPE_SPV_AMD_GCN_SHADER: return IR(418, 3);
    case SPV_EXT_INST_TYPE_SPV_AMD_SHADER_BALLOT: return IR(421, 4);
    case SPV_EXT_INST_TYPE_SPV_AMD_SHADER_EXPLICIT_VERTEX_PARAMETER: return IR(425, 1);
    case SPV_EXT_INST_TYPE_SPV_AMD_SHADER_TRINARY_MINMAX: return IR(426, 9);
    case SPV_EXT_INST_TYPE_TOSA_001000_1: return IR(435, 66);
    default: break;
  }
  return IR(0,0);
}

// Extended instruction opcode names sorted by extended instruction kind, then opcode name.
// The fields in order are:
//   name
//   index into kExtInstByValue
static const std::array<NameIndex, 501> kExtInstNames{{
    {IR(54867, 5), 0}, // CALL in arm_experimental_ml_operations
    {IR(54872, 8), 1}, // MIN_SAD in arm_motion_engine_100
    {IR(54880, 13), 2}, // MIN_SAD_COST in arm_motion_engine_100
    {IR(54893, 8), 3}, // RAW_SAD in arm_motion_engine_100
    {IR(54915, 21), 5}, // DebugCompilationUnit in debuginfo
    {IR(55642, 13), 32}, // DebugDeclare in debuginfo
    {IR(55714, 16), 35}, // DebugExpression in debuginfo
    {IR(55458, 14), 24}, // DebugFunction in debuginfo
    {IR(55433, 25), 23}, // DebugFunctionDeclaration in debuginfo
    {IR(55413, 20), 22}, // DebugGlobalVariable in debuginfo
    {IR(54901, 14), 4}, // DebugInfoNone in debuginfo
    {IR(55545, 15), 29}, // DebugInlinedAt in debuginfo
    {IR(55621, 21), 31}, // DebugInlinedVariable in debuginfo
    {IR(55472, 18), 25}, // DebugLexicalBlock in debuginfo
    {IR(55490, 31), 26}, // DebugLexicalBlockDiscriminator in debuginfo
    {IR(55602, 19), 30}, // DebugLocalVariable in debuginfo
    {IR(55730, 14), 36}, // DebugMacroDef in debuginfo
    {IR(55744, 16), 37}, // DebugMacroUndef in debuginfo
    {IR(55532, 13), 28}, // DebugNoScope in debuginfo
    {IR(55699, 15), 34}, // DebugOperation in debuginfo
    {IR(55521, 11), 27}, // DebugScope in debuginfo
    {IR(55111, 15), 9}, // DebugTypeArray in debuginfo
    {IR(54988, 15), 6}, // DebugTypeBasic in debuginfo
    {IR(55225, 19), 14}, // DebugTypeComposite in debuginfo
    {IR(55173, 14), 13}, // DebugTypeEnum in debuginfo
    {IR(55155, 18), 12}, // DebugTypeFunction in debuginfo
    {IR(55260, 21), 16}, // DebugTypeInheritance in debuginfo
    {IR(55244, 16), 15}, // DebugTypeMember in debuginfo
    {IR(55037, 17), 7}, // DebugTypePointer in debuginfo
    {IR(55281, 21), 17}, // DebugTypePtrToMember in debuginfo
    {IR(55092, 19), 8}, // DebugTypeQualifier in debuginfo
    {IR(55302, 18), 18}, // DebugTypeTemplate in debuginfo
    {IR(55320, 27), 19}, // DebugTypeTemplateParameter in debuginfo
    {IR(55382, 31), 21}, // DebugTypeTemplateParameterPack in debuginfo
    {IR(55347, 35), 20}, // DebugTypeTemplateTemplateParameter in debuginfo
    {IR(55126, 16), 10}, // DebugTypeVector in debuginfo
    {IR(55142, 13), 11}, // DebugTypedef in debuginfo
    {IR(55655, 11), 33}, // DebugValue in debuginfo
    {IR(55854, 5), 54}, // Acos in glsl_std_450
    {IR(55885, 6), 60}, // Acosh in glsl_std_450
    {IR(55849, 5), 53}, // Asin in glsl_std_450
    {IR(55879, 6), 59}, // Asinh in glsl_std_450
    {IR(55859, 5), 55}, // Atan in glsl_std_450
    {IR(55897, 6), 62}, // Atan2 in glsl_std_450
    {IR(55891, 6), 61}, // Atanh in glsl_std_450
    {IR(55810, 5), 46}, // Ceil in glsl_std_450
    {IR(55841, 4), 51}, // Cos in glsl_std_450
    {IR(55869, 5), 57}, // Cosh in glsl_std_450
    {IR(56281, 6), 105}, // Cross in glsl_std_450
    {IR(55829, 8), 49}, // Degrees in glsl_std_450
    {IR(55942, 12), 70}, // Determinant in glsl_std_450
    {IR(56272, 9), 104}, // Distance in glsl_std_450
    {IR(55907, 4), 64}, // Exp in glsl_std_450
    {IR(55915, 5), 66}, // Exp2 in glsl_std_450
    {IR(55782, 5), 41}, // FAbs in glsl_std_450
    {IR(56014, 7), 80}, // FClamp in glsl_std_450
    {IR(55999, 5), 77}, // FMax in glsl_std_450
    {IR(55984, 5), 74}, // FMin in glsl_std_450
    {IR(56035, 5), 83}, // FMix in glsl_std_450
    {IR(55792, 6), 43}, // FSign in glsl_std_450
    {IR(56297, 12), 107}, // FaceForward in glsl_std_450
    {IR(56325, 9), 110}, // FindILsb in glsl_std_450
    {IR(56334, 9), 111}, // FindSMsb in glsl_std_450
    {IR(56343, 9), 112}, // FindUMsb in glsl_std_450
    {IR(55804, 6), 45}, // Floor in glsl_std_450
    {IR(56061, 4), 87}, // Fma in glsl_std_450
    {IR(55815, 6), 47}, // Fract in glsl_std_450
    {IR(56065, 6), 88}, // Frexp in glsl_std_450
    {IR(56071, 12), 89}, // FrexpStruct in glsl_std_450
    {IR(56040, 5), 84}, // IMix in glsl_std_450
    {IR(56352, 22), 113}, // InterpolateAtCentroid in glsl_std_450
    {IR(56394, 20), 115}, // InterpolateAtOffset in glsl_std_450
    {IR(56374, 20), 114}, // InterpolateAtSample in glsl_std_450
    {IR(55930, 12), 69}, // InverseSqrt in glsl_std_450
    {IR(56083, 6), 90}, // Ldexp in glsl_std_450
    {IR(56265, 7), 103}, // Length in glsl_std_450
    {IR(55911, 4), 65}, // Log in glsl_std_450
    {IR(55920, 5), 67}, // Log2 in glsl_std_450
    {IR(55954, 14), 71}, // MatrixInverse in glsl_std_450
    {IR(55968, 5), 72}, // Modf in glsl_std_450
    {IR(55973, 11), 73}, // ModfStruct in glsl_std_450
    {IR(56424, 7), 118}, // NClamp in glsl_std_450
    {IR(56419, 5), 117}, // NMax in glsl_std_450
    {IR(56414, 5), 116}, // NMin in glsl_std_450
    {IR(56287, 10), 106}, // Normalize in glsl_std_450
    {IR(56156, 15), 96}, // PackDouble2x32 in glsl_std_450
    {IR(56143, 13), 95}, // PackHalf2x16 in glsl_std_450
    {IR(56115, 14), 93}, // PackSnorm2x16 in glsl_std_450
    {IR(56089, 13), 91}, // PackSnorm4x8 in glsl_std_450
    {IR(56129, 14), 94}, // PackUnorm2x16 in glsl_std_450
    {IR(56102, 13), 92}, // PackUnorm4x8 in glsl_std_450
    {IR(55903, 4), 63}, // Pow in glsl_std_450
    {IR(55821, 8), 48}, // Radians in glsl_std_450
    {IR(56309, 8), 108}, // Reflect in glsl_std_450
    {IR(56317, 8), 109}, // Refract in glsl_std_450
    {IR(55760, 6), 38}, // Round in glsl_std_450
    {IR(55766, 10), 39}, // RoundEven in glsl_std_450
    {IR(55787, 5), 42}, // SAbs in glsl_std_450
    {IR(56028, 7), 82}, // SClamp in glsl_std_450
    {IR(56009, 5), 79}, // SMax in glsl_std_450
    {IR(55994, 5), 76}, // SMin in glsl_std_450
    {IR(55798, 6), 44}, // SSign in glsl_std_450
    {IR(55837, 4), 50}, // Sin in glsl_std_450
    {IR(55864, 5), 56}, // Sinh in glsl_std_450
    {IR(56050, 11), 86}, // SmoothStep in glsl_std_450
    {IR(55925, 5), 68}, // Sqrt in glsl_std_450
    {IR(56045, 5), 85}, // Step in glsl_std_450
    {IR(55845, 4), 52}, // Tan in glsl_std_450
    {IR(55874, 5), 58}, // Tanh in glsl_std_450
    {IR(55776, 6), 40}, // Trunc in glsl_std_450
    {IR(56021, 7), 81}, // UClamp in glsl_std_450
    {IR(56004, 5), 78}, // UMax in glsl_std_450
    {IR(55989, 5), 75}, // UMin in glsl_std_450
    {IR(56248, 17), 102}, // UnpackDouble2x32 in glsl_std_450
    {IR(56203, 15), 99}, // UnpackHalf2x16 in glsl_std_450
    {IR(56171, 16), 97}, // UnpackSnorm2x16 in glsl_std_450
    {IR(56218, 15), 100}, // UnpackSnorm4x8 in glsl_std_450
    {IR(56187, 16), 98}, // UnpackUnorm2x16 in glsl_std_450
    {IR(56233, 15), 101}, // UnpackUnorm4x8 in glsl_std_450
    {IR(56431, 13), 120}, // ArgumentInfo in nonsemantic_clspvreflection
    {IR(56526, 24), 125}, // ArgumentPodPushConstant in nonsemantic_clspvreflection
    {IR(56482, 25), 123}, // ArgumentPodStorageBuffer in nonsemantic_clspvreflection
    {IR(56507, 19), 124}, // ArgumentPodUniform in nonsemantic_clspvreflection
    {IR(56960, 28), 144}, // ArgumentPointerPushConstant in nonsemantic_clspvreflection
    {IR(56988, 23), 145}, // ArgumentPointerUniform in nonsemantic_clspvreflection
    {IR(56550, 21), 126}, // ArgumentSampledImage in nonsemantic_clspvreflection
    {IR(56592, 16), 128}, // ArgumentSampler in nonsemantic_clspvreflection
    {IR(56444, 22), 121}, // ArgumentStorageBuffer in nonsemantic_clspvreflection
    {IR(56571, 21), 127}, // ArgumentStorageImage in nonsemantic_clspvreflection
    {IR(57248, 27), 152}, // ArgumentStorageTexelBuffer in nonsemantic_clspvreflection
    {IR(56466, 16), 122}, // ArgumentUniform in nonsemantic_clspvreflection
    {IR(57275, 27), 153}, // ArgumentUniformTexelBuffer in nonsemantic_clspvreflection
    {IR(56608, 18), 129}, // ArgumentWorkgroup in nonsemantic_clspvreflection
    {IR(57302, 32), 154}, // ConstantDataPointerPushConstant in nonsemantic_clspvreflection
    {IR(56856, 26), 139}, // ConstantDataStorageBuffer in nonsemantic_clspvreflection
    {IR(56882, 20), 140}, // ConstantDataUniform in nonsemantic_clspvreflection
    {IR(57126, 45), 149}, // ImageArgumentInfoChannelDataTypePushConstant in nonsemantic_clspvreflection
    {IR(57208, 40), 151}, // ImageArgumentInfoChannelDataTypeUniform in nonsemantic_clspvreflection
    {IR(57084, 42), 148}, // ImageArgumentInfoChannelOrderPushConstant in nonsemantic_clspvreflection
    {IR(57171, 37), 150}, // ImageArgumentInfoChannelOrderUniform in nonsemantic_clspvreflection
    {IR(6278, 7), 119}, // Kernel in nonsemantic_clspvreflection
    {IR(9971, 15), 141}, // LiteralSampler in nonsemantic_clspvreflection
    {IR(57443, 34), 159}, // NormalizedSamplerMaskPushConstant in nonsemantic_clspvreflection
    {IR(57411, 32), 158}, // PrintfBufferPointerPushConstant in nonsemantic_clspvreflection
    {IR(57385, 26), 157}, // PrintfBufferStorageBuffer in nonsemantic_clspvreflection
    {IR(57374, 11), 156}, // PrintfInfo in nonsemantic_clspvreflection
    {IR(57334, 40), 155}, // ProgramScopeVariablePointerPushConstant in nonsemantic_clspvreflection
    {IR(57046, 38), 147}, // ProgramScopeVariablePointerRelocation in nonsemantic_clspvreflection
    {IR(57011, 35), 146}, // ProgramScopeVariablesStorageBuffer in nonsemantic_clspvreflection
    {IR(56902, 30), 142}, // PropertyRequiredWorkgroupSize in nonsemantic_clspvreflection
    {IR(56722, 30), 134}, // PushConstantEnqueuedLocalSize in nonsemantic_clspvreflection
    {IR(56697, 25), 133}, // PushConstantGlobalOffset in nonsemantic_clspvreflection
    {IR(56752, 23), 135}, // PushConstantGlobalSize in nonsemantic_clspvreflection
    {IR(56800, 26), 137}, // PushConstantNumWorkgroups in nonsemantic_clspvreflection
    {IR(56826, 30), 138}, // PushConstantRegionGroupOffset in nonsemantic_clspvreflection
    {IR(56775, 25), 136}, // PushConstantRegionOffset in nonsemantic_clspvreflection
    {IR(56652, 25), 131}, // SpecConstantGlobalOffset in nonsemantic_clspvreflection
    {IR(56932, 28), 143}, // SpecConstantSubgroupMaxSize in nonsemantic_clspvreflection
    {IR(56677, 20), 132}, // SpecConstantWorkDim in nonsemantic_clspvreflection
    {IR(56626, 26), 130}, // SpecConstantWorkgroupSize in nonsemantic_clspvreflection
    {IR(57477, 22), 160}, // WorkgroupVariableSize in nonsemantic_clspvreflection
    {IR(57499, 12), 161}, // DebugPrintf in nonsemantic_debugprintf
    {IR(57511, 11), 162}, // DebugGraph in nonsemantic_graph_debuginfo
    {IR(55699, 15), 163}, // DebugOperation in nonsemantic_graph_debuginfo
    {IR(57522, 12), 164}, // DebugTensor in nonsemantic_graph_debuginfo
    {IR(57633, 21), 205}, // DebugBuildIdentifier in nonsemantic_shader_debuginfo
    {IR(54915, 21), 166}, // DebugCompilationUnit in nonsemantic_shader_debuginfo
    {IR(55642, 13), 193}, // DebugDeclare in nonsemantic_shader_debuginfo
    {IR(57671, 16), 207}, // DebugEntryPoint in nonsemantic_shader_debuginfo
    {IR(55714, 16), 196}, // DebugExpression in nonsemantic_shader_debuginfo
    {IR(55458, 14), 185}, // DebugFunction in nonsemantic_shader_debuginfo
    {IR(55433, 25), 184}, // DebugFunctionDeclaration in nonsemantic_shader_debuginfo
    {IR(57566, 24), 201}, // DebugFunctionDefinition in nonsemantic_shader_debuginfo
    {IR(55413, 20), 183}, // DebugGlobalVariable in nonsemantic_shader_debuginfo
    {IR(57534, 20), 199}, // DebugImportedEntity in nonsemantic_shader_debuginfo
    {IR(54901, 14), 165}, // DebugInfoNone in nonsemantic_shader_debuginfo
    {IR(55545, 15), 190}, // DebugInlinedAt in nonsemantic_shader_debuginfo
    {IR(55621, 21), 192}, // DebugInlinedVariable in nonsemantic_shader_debuginfo
    {IR(55472, 18), 186}, // DebugLexicalBlock in nonsemantic_shader_debuginfo
    {IR(55490, 31), 187}, // DebugLexicalBlockDiscriminator in nonsemantic_shader_debuginfo
    {IR(57611, 10), 203}, // DebugLine in nonsemantic_shader_debuginfo
    {IR(55602, 19), 191}, // DebugLocalVariable in nonsemantic_shader_debuginfo
    {IR(55730, 14), 197}, // DebugMacroDef in nonsemantic_shader_debuginfo
    {IR(55744, 16), 198}, // DebugMacroUndef in nonsemantic_shader_debuginfo
    {IR(57621, 12), 204}, // DebugNoLine in nonsemantic_shader_debuginfo
    {IR(55532, 13), 189}, // DebugNoScope in nonsemantic_shader_debuginfo
    {IR(55699, 15), 195}, // DebugOperation in nonsemantic_shader_debuginfo
    {IR(55521, 11), 188}, // DebugScope in nonsemantic_shader_debuginfo
    {IR(57554, 12), 200}, // DebugSource in nonsemantic_shader_debuginfo
    {IR(57590, 21), 202}, // DebugSourceContinued in nonsemantic_shader_debuginfo
    {IR(57654, 17), 206}, // DebugStoragePath in nonsemantic_shader_debuginfo
    {IR(55111, 15), 170}, // DebugTypeArray in nonsemantic_shader_debuginfo
    {IR(54988, 15), 167}, // DebugTypeBasic in nonsemantic_shader_debuginfo
    {IR(55225, 19), 175}, // DebugTypeComposite in nonsemantic_shader_debuginfo
    {IR(57724, 30), 210}, // DebugTypeCooperativeMatrixKHR in nonsemantic_shader_debuginfo
    {IR(55173, 14), 174}, // DebugTypeEnum in nonsemantic_shader_debuginfo
    {IR(55155, 18), 173}, // DebugTypeFunction in nonsemantic_shader_debuginfo
    {IR(55260, 21), 177}, // DebugTypeInheritance in nonsemantic_shader_debuginfo
    {IR(57687, 16), 208}, // DebugTypeMatrix in nonsemantic_shader_debuginfo
    {IR(55244, 16), 176}, // DebugTypeMember in nonsemantic_shader_debuginfo
    {IR(55037, 17), 168}, // DebugTypePointer in nonsemantic_shader_debuginfo
    {IR(55281, 21), 178}, // DebugTypePtrToMember in nonsemantic_shader_debuginfo
    {IR(55092, 19), 169}, // DebugTypeQualifier in nonsemantic_shader_debuginfo
    {IR(55302, 18), 179}, // DebugTypeTemplate in nonsemantic_shader_debuginfo
    {IR(55320, 27), 180}, // DebugTypeTemplateParameter in nonsemantic_shader_debuginfo
    {IR(55382, 31), 182}, // DebugTypeTemplateParameterPack in nonsemantic_shader_debuginfo
    {IR(55347, 35), 181}, // DebugTypeTemplateTemplateParameter in nonsemantic_shader_debuginfo
    {IR(55126, 16), 171}, // DebugTypeVector in nonsemantic_shader_debuginfo
    {IR(57703, 21), 209}, // DebugTypeVectorIdEXT in nonsemantic_shader_debuginfo
    {IR(55142, 13), 172}, // DebugTypedef in nonsemantic_shader_debuginfo
    {IR(55655, 11), 194}, // DebugValue in nonsemantic_shader_debuginfo
    {IR(57754, 14), 211}, // Configuration in nonsemantic_vkspreflection
    {IR(57830, 20), 216}, // DescriptorSetBuffer in nonsemantic_vkspreflection
    {IR(57850, 19), 217}, // DescriptorSetImage in nonsemantic_vkspreflection
    {IR(57869, 21), 218}, // DescriptorSetSampler in nonsemantic_vkspreflection
    {IR(57793, 14), 214}, // PushConstants in nonsemantic_vkspreflection
    {IR(57807, 23), 215}, // SpecializationMapEntry in nonsemantic_vkspreflection
    {IR(57768, 13), 212}, // StartCounter in nonsemantic_vkspreflection
    {IR(57781, 12), 213}, // StopCounter in nonsemantic_vkspreflection
    {IR(54915, 21), 220}, // DebugCompilationUnit in opencl_debuginfo_100
    {IR(55642, 13), 247}, // DebugDeclare in opencl_debuginfo_100
    {IR(55714, 16), 250}, // DebugExpression in opencl_debuginfo_100
    {IR(55458, 14), 239}, // DebugFunction in opencl_debuginfo_100
    {IR(55433, 25), 238}, // DebugFunctionDeclaration in opencl_debuginfo_100
    {IR(55413, 20), 237}, // DebugGlobalVariable in opencl_debuginfo_100
    {IR(57534, 20), 253}, // DebugImportedEntity in opencl_debuginfo_100
    {IR(54901, 14), 219}, // DebugInfoNone in opencl_debuginfo_100
    {IR(55545, 15), 244}, // DebugInlinedAt in opencl_debuginfo_100
    {IR(55621, 21), 246}, // DebugInlinedVariable in opencl_debuginfo_100
    {IR(55472, 18), 240}, // DebugLexicalBlock in opencl_debuginfo_100
    {IR(55490, 31), 241}, // DebugLexicalBlockDiscriminator in opencl_debuginfo_100
    {IR(55602, 19), 245}, // DebugLocalVariable in opencl_debuginfo_100
    {IR(55730, 14), 251}, // DebugMacroDef in opencl_debuginfo_100
    {IR(55744, 16), 252}, // DebugMacroUndef in opencl_debuginfo_100
    {IR(58190, 17), 255}, // DebugModuleINTEL in opencl_debuginfo_100
    {IR(55532, 13), 243}, // DebugNoScope in opencl_debuginfo_100
    {IR(55699, 15), 249}, // DebugOperation in opencl_debuginfo_100
    {IR(55521, 11), 242}, // DebugScope in opencl_debuginfo_100
    {IR(57554, 12), 254}, // DebugSource in opencl_debuginfo_100
    {IR(55111, 15), 224}, // DebugTypeArray in opencl_debuginfo_100
    {IR(54988, 15), 221}, // DebugTypeBasic in opencl_debuginfo_100
    {IR(55225, 19), 229}, // DebugTypeComposite in opencl_debuginfo_100
    {IR(55173, 14), 228}, // DebugTypeEnum in opencl_debuginfo_100
    {IR(55155, 18), 227}, // DebugTypeFunction in opencl_debuginfo_100
    {IR(55260, 21), 231}, // DebugTypeInheritance in opencl_debuginfo_100
    {IR(55244, 16), 230}, // DebugTypeMember in opencl_debuginfo_100
    {IR(55037, 17), 222}, // DebugTypePointer in opencl_debuginfo_100
    {IR(55281, 21), 232}, // DebugTypePtrToMember in opencl_debuginfo_100
    {IR(55092, 19), 223}, // DebugTypeQualifier in opencl_debuginfo_100
    {IR(55302, 18), 233}, // DebugTypeTemplate in opencl_debuginfo_100
    {IR(55320, 27), 234}, // DebugTypeTemplateParameter in opencl_debuginfo_100
    {IR(55382, 31), 236}, // DebugTypeTemplateParameterPack in opencl_debuginfo_100
    {IR(55347, 35), 235}, // DebugTypeTemplateTemplateParameter in opencl_debuginfo_100
    {IR(55126, 16), 225}, // DebugTypeVector in opencl_debuginfo_100
    {IR(55142, 13), 226}, // DebugTypedef in opencl_debuginfo_100
    {IR(55655, 11), 248}, // DebugValue in opencl_debuginfo_100
    {IR(58207, 5), 256}, // acos in opencl_std_100
    {IR(58212, 6), 257}, // acosh in opencl_std_100
    {IR(58218, 7), 258}, // acospi in opencl_std_100
    {IR(58225, 5), 259}, // asin in opencl_std_100
    {IR(58230, 6), 260}, // asinh in opencl_std_100
    {IR(58236, 7), 261}, // asinpi in opencl_std_100
    {IR(58243, 5), 262}, // atan in opencl_std_100
    {IR(58248, 6), 263}, // atan2 in opencl_std_100
    {IR(58267, 8), 266}, // atan2pi in opencl_std_100
    {IR(58254, 6), 264}, // atanh in opencl_std_100
    {IR(58260, 7), 265}, // atanpi in opencl_std_100
    {IR(59458, 10), 412}, // bitselect in opencl_std_100
    {IR(58275, 5), 267}, // cbrt in opencl_std_100
    {IR(58280, 5), 268}, // ceil in opencl_std_100
    {IR(59130, 4), 377}, // clz in opencl_std_100
    {IR(58285, 9), 269}, // copysign in opencl_std_100
    {IR(58294, 4), 270}, // cos in opencl_std_100
    {IR(58298, 5), 271}, // cosh in opencl_std_100
    {IR(58303, 6), 272}, // cospi in opencl_std_100
    {IR(58974, 6), 360}, // cross in opencl_std_100
    {IR(59134, 4), 378}, // ctz in opencl_std_100
    {IR(58909, 8), 352}, // degrees in opencl_std_100
    {IR(58980, 9), 361}, // distance in opencl_std_100
    {IR(58314, 4), 274}, // erf in opencl_std_100
    {IR(58309, 5), 273}, // erfc in opencl_std_100
    {IR(58318, 4), 275}, // exp in opencl_std_100
    {IR(58327, 6), 277}, // exp10 in opencl_std_100
    {IR(58322, 5), 276}, // exp2 in opencl_std_100
    {IR(58333, 6), 278}, // expm1 in opencl_std_100
    {IR(58339, 5), 279}, // fabs in opencl_std_100
    {IR(59006, 14), 364}, // fast_distance in opencl_std_100
    {IR(59020, 12), 365}, // fast_length in opencl_std_100
    {IR(59032, 15), 366}, // fast_normalize in opencl_std_100
    {IR(58902, 7), 351}, // fclamp in opencl_std_100
    {IR(58344, 5), 280}, // fdim in opencl_std_100
    {IR(58349, 6), 281}, // floor in opencl_std_100
    {IR(58355, 4), 282}, // fma in opencl_std_100
    {IR(58359, 5), 283}, // fmax in opencl_std_100
    {IR(58917, 12), 353}, // fmax_common in opencl_std_100
    {IR(58364, 5), 284}, // fmin in opencl_std_100
    {IR(58929, 12), 354}, // fmin_common in opencl_std_100
    {IR(58369, 5), 285}, // fmod in opencl_std_100
    {IR(58374, 6), 286}, // fract in opencl_std_100
    {IR(58380, 6), 287}, // frexp in opencl_std_100
    {IR(58592, 9), 323}, // half_cos in opencl_std_100
    {IR(58601, 12), 324}, // half_divide in opencl_std_100
    {IR(58613, 9), 325}, // half_exp in opencl_std_100
    {IR(58632, 11), 327}, // half_exp10 in opencl_std_100
    {IR(58622, 10), 326}, // half_exp2 in opencl_std_100
    {IR(58643, 9), 328}, // half_log in opencl_std_100
    {IR(58662, 11), 330}, // half_log10 in opencl_std_100
    {IR(58652, 10), 329}, // half_log2 in opencl_std_100
    {IR(58673, 10), 331}, // half_powr in opencl_std_100
    {IR(58683, 11), 332}, // half_recip in opencl_std_100
    {IR(58694, 11), 333}, // half_rsqrt in opencl_std_100
    {IR(58705, 9), 334}, // half_sin in opencl_std_100
    {IR(58714, 10), 335}, // half_sqrt in opencl_std_100
    {IR(58724, 9), 336}, // half_tan in opencl_std_100
    {IR(58386, 6), 288}, // hypot in opencl_std_100
    {IR(58392, 6), 289}, // ilogb in opencl_std_100
    {IR(58398, 6), 290}, // ldexp in opencl_std_100
    {IR(58989, 7), 362}, // length in opencl_std_100
    {IR(58404, 7), 291}, // lgamma in opencl_std_100
    {IR(58411, 9), 292}, // lgamma_r in opencl_std_100
    {IR(58420, 4), 293}, // log in opencl_std_100
    {IR(58429, 6), 295}, // log10 in opencl_std_100
    {IR(58435, 6), 296}, // log1p in opencl_std_100
    {IR(58424, 5), 294}, // log2 in opencl_std_100
    {IR(58441, 5), 297}, // logb in opencl_std_100
    {IR(58446, 4), 298}, // mad in opencl_std_100
    {IR(58450, 7), 299}, // maxmag in opencl_std_100
    {IR(58457, 7), 300}, // minmag in opencl_std_100
    {IR(58941, 4), 355}, // mix in opencl_std_100
    {IR(58464, 5), 301}, // modf in opencl_std_100
    {IR(58469, 4), 302}, // nan in opencl_std_100
    {IR(58733, 11), 337}, // native_cos in opencl_std_100
    {IR(58744, 14), 338}, // native_divide in opencl_std_100
    {IR(58758, 11), 339}, // native_exp in opencl_std_100
    {IR(58781, 13), 341}, // native_exp10 in opencl_std_100
    {IR(58769, 12), 340}, // native_exp2 in opencl_std_100
    {IR(58794, 11), 342}, // native_log in opencl_std_100
    {IR(58817, 13), 344}, // native_log10 in opencl_std_100
    {IR(58805, 12), 343}, // native_log2 in opencl_std_100
    {IR(58830, 12), 345}, // native_powr in opencl_std_100
    {IR(58842, 13), 346}, // native_recip in opencl_std_100
    {IR(58855, 13), 347}, // native_rsqrt in opencl_std_100
    {IR(58868, 11), 348}, // native_sin in opencl_std_100
    {IR(58879, 12), 349}, // native_sqrt in opencl_std_100
    {IR(58891, 11), 350}, // native_tan in opencl_std_100
    {IR(58473, 10), 303}, // nextafter in opencl_std_100
    {IR(58996, 10), 363}, // normalize in opencl_std_100
    {IR(59249, 9), 392}, // popcount in opencl_std_100
    {IR(58483, 4), 304}, // pow in opencl_std_100
    {IR(58487, 5), 305}, // pown in opencl_std_100
    {IR(58492, 5), 306}, // powr in opencl_std_100
    {IR(59449, 9), 411}, // prefetch in opencl_std_100
    {IR(59442, 7), 410}, // printf in opencl_std_100
    {IR(58945, 8), 356}, // radians in opencl_std_100
    {IR(58497, 10), 307}, // remainder in opencl_std_100
    {IR(58507, 7), 308}, // remquo in opencl_std_100
    {IR(58514, 5), 309}, // rint in opencl_std_100
    {IR(58519, 6), 310}, // rootn in opencl_std_100
    {IR(59200, 7), 387}, // rotate in opencl_std_100
    {IR(58525, 6), 311}, // round in opencl_std_100
    {IR(58531, 6), 312}, // rsqrt in opencl_std_100
    {IR(59047, 6), 367}, // s_abs in opencl_std_100
    {IR(59053, 11), 368}, // s_abs_diff in opencl_std_100
    {IR(59064, 10), 369}, // s_add_sat in opencl_std_100
    {IR(59114, 8), 375}, // s_clamp in opencl_std_100
    {IR(59084, 7), 371}, // s_hadd in opencl_std_100
    {IR(59258, 8), 393}, // s_mad24 in opencl_std_100
    {IR(59138, 9), 379}, // s_mad_hi in opencl_std_100
    {IR(59157, 10), 381}, // s_mad_sat in opencl_std_100
    {IR(59167, 6), 382}, // s_max in opencl_std_100
    {IR(59179, 6), 384}, // s_min in opencl_std_100
    {IR(59274, 8), 395}, // s_mul24 in opencl_std_100
    {IR(59191, 9), 386}, // s_mul_hi in opencl_std_100
    {IR(59098, 8), 373}, // s_rhadd in opencl_std_100
    {IR(59207, 10), 388}, // s_sub_sat in opencl_std_100
    {IR(59238, 11), 391}, // s_upsample in opencl_std_100
    {IR(59468, 7), 413}, // select in opencl_std_100
    {IR(59425, 8), 408}, // shuffle in opencl_std_100
    {IR(59433, 9), 409}, // shuffle2 in opencl_std_100
    {IR(58969, 5), 359}, // sign in opencl_std_100
    {IR(58537, 4), 313}, // sin in opencl_std_100
    {IR(58541, 7), 314}, // sincos in opencl_std_100
    {IR(58548, 5), 315}, // sinh in opencl_std_100
    {IR(58553, 6), 316}, // sinpi in opencl_std_100
    {IR(58958, 11), 358}, // smoothstep in opencl_std_100
    {IR(58559, 5), 317}, // sqrt in opencl_std_100
    {IR(58953, 5), 357}, // step in opencl_std_100
    {IR(58564, 4), 318}, // tan in opencl_std_100
    {IR(58568, 5), 319}, // tanh in opencl_std_100
    {IR(58573, 6), 320}, // tanpi in opencl_std_100
    {IR(58579, 7), 321}, // tgamma in opencl_std_100
    {IR(58586, 6), 322}, // trunc in opencl_std_100
    {IR(59475, 6), 414}, // u_abs in opencl_std_100
    {IR(59481, 11), 415}, // u_abs_diff in opencl_std_100
    {IR(59074, 10), 370}, // u_add_sat in opencl_std_100
    {IR(59122, 8), 376}, // u_clamp in opencl_std_100
    {IR(59091, 7), 372}, // u_hadd in opencl_std_100
    {IR(59266, 8), 394}, // u_mad24 in opencl_std_100
    {IR(59501, 9), 417}, // u_mad_hi in opencl_std_100
    {IR(59147, 10), 380}, // u_mad_sat in opencl_std_100
    {IR(59173, 6), 383}, // u_max in opencl_std_100
    {IR(59185, 6), 385}, // u_min in opencl_std_100
    {IR(59282, 8), 396}, // u_mul24 in opencl_std_100
    {IR(59492, 9), 416}, // u_mul_hi in opencl_std_100
    {IR(59106, 8), 374}, // u_rhadd in opencl_std_100
    {IR(59217, 10), 389}, // u_sub_sat in opencl_std_100
    {IR(59227, 11), 390}, // u_upsample in opencl_std_100
    {IR(59305, 11), 399}, // vload_half in opencl_std_100
    {IR(59316, 12), 400}, // vload_halfn in opencl_std_100
    {IR(59382, 13), 405}, // vloada_halfn in opencl_std_100
    {IR(59290, 7), 397}, // vloadn in opencl_std_100
    {IR(59328, 12), 401}, // vstore_half in opencl_std_100
    {IR(59340, 14), 402}, // vstore_half_r in opencl_std_100
    {IR(59354, 13), 403}, // vstore_halfn in opencl_std_100
    {IR(59367, 15), 404}, // vstore_halfn_r in opencl_std_100
    {IR(59395, 14), 406}, // vstorea_halfn in opencl_std_100
    {IR(59409, 16), 407}, // vstorea_halfn_r in opencl_std_100
    {IR(59297, 8), 398}, // vstoren in opencl_std_100
    {IR(59527, 17), 419}, // CubeFaceCoordAMD in spv_amd_gcn_shader
    {IR(59510, 17), 418}, // CubeFaceIndexAMD in spv_amd_gcn_shader
    {IR(59544, 8), 420}, // TimeAMD in spv_amd_gcn_shader
    {IR(59621, 9), 424}, // MbcntAMD in spv_amd_shader_ballot
    {IR(59552, 22), 421}, // SwizzleInvocationsAMD in spv_amd_shader_ballot
    {IR(59574, 28), 422}, // SwizzleInvocationsMaskedAMD in spv_amd_shader_ballot
    {IR(59602, 19), 423}, // WriteInvocationAMD in spv_amd_shader_ballot
    {IR(59630, 23), 425}, // InterpolateAtVertexAMD in spv_amd_shader_explicit_vertex_parameter
    {IR(59680, 9), 429}, // FMax3AMD in spv_amd_shader_trinary_minmax
    {IR(59707, 9), 432}, // FMid3AMD in spv_amd_shader_trinary_minmax
    {IR(59653, 9), 426}, // FMin3AMD in spv_amd_shader_trinary_minmax
    {IR(59698, 9), 431}, // SMax3AMD in spv_amd_shader_trinary_minmax
    {IR(59725, 9), 434}, // SMid3AMD in spv_amd_shader_trinary_minmax
    {IR(59671, 9), 428}, // SMin3AMD in spv_amd_shader_trinary_minmax
    {IR(59689, 9), 430}, // UMax3AMD in spv_amd_shader_trinary_minmax
    {IR(59716, 9), 433}, // UMid3AMD in spv_amd_shader_trinary_minmax
    {IR(59662, 9), 427}, // UMin3AMD in spv_amd_shader_trinary_minmax
    {IR(60031, 4), 466}, // ABS in tosa_001000_1
    {IR(59854, 4), 449}, // ADD in tosa_001000_1
    {IR(59734, 7), 435}, // ARGMAX in tosa_001000_1
    {IR(59858, 23), 450}, // ARITHMETIC_RIGHT_SHIFT in tosa_001000_1
    {IR(59741, 11), 436}, // AVG_POOL2D in tosa_001000_1
    {IR(59881, 12), 451}, // BITWISE_AND in tosa_001000_1
    {IR(60035, 12), 467}, // BITWISE_NOT in tosa_001000_1
    {IR(59893, 11), 452}, // BITWISE_OR in tosa_001000_1
    {IR(59904, 12), 453}, // BITWISE_XOR in tosa_001000_1
    {IR(60289, 5), 499}, // CAST in tosa_001000_1
    {IR(60047, 5), 468}, // CEIL in tosa_001000_1
    {IR(59831, 6), 445}, // CLAMP in tosa_001000_1
    {IR(60052, 4), 469}, // CLZ in tosa_001000_1
    {IR(60219, 7), 489}, // CONCAT in tosa_001000_1
    {IR(59752, 7), 437}, // CONV2D in tosa_001000_1
    {IR(59759, 7), 438}, // CONV3D in tosa_001000_1
    {IR(60056, 4), 470}, // COS in tosa_001000_1
    {IR(59766, 17), 439}, // DEPTHWISE_CONV2D in tosa_001000_1
    {IR(60121, 6), 480}, // EQUAL in tosa_001000_1
    {IR(59837, 4), 446}, // ERF in tosa_001000_1
    {IR(60060, 4), 471}, // EXP in tosa_001000_1
    {IR(59783, 6), 440}, // FFT2D in tosa_001000_1
    {IR(60064, 6), 472}, // FLOOR in tosa_001000_1
    {IR(60267, 7), 496}, // GATHER in tosa_001000_1
    {IR(60127, 8), 481}, // GREATER in tosa_001000_1
    {IR(60135, 14), 482}, // GREATER_EQUAL in tosa_001000_1
    {IR(59916, 7), 454}, // INTDIV in tosa_001000_1
    {IR(60070, 4), 473}, // LOG in tosa_001000_1
    {IR(59923, 12), 455}, // LOGICAL_AND in tosa_001000_1
    {IR(59935, 19), 456}, // LOGICAL_LEFT_SHIFT in tosa_001000_1
    {IR(60074, 12), 474}, // LOGICAL_NOT in tosa_001000_1
    {IR(59974, 11), 458}, // LOGICAL_OR in tosa_001000_1
    {IR(59954, 20), 457}, // LOGICAL_RIGHT_SHIFT in tosa_001000_1
    {IR(59985, 12), 459}, // LOGICAL_XOR in tosa_001000_1
    {IR(59789, 7), 441}, // MATMUL in tosa_001000_1
    {IR(59997, 8), 460}, // MAXIMUM in tosa_001000_1
    {IR(59796, 11), 442}, // MAX_POOL2D in tosa_001000_1
    {IR(60005, 8), 461}, // MINIMUM in tosa_001000_1
    {IR(60013, 4), 462}, // MUL in tosa_001000_1
    {IR(60086, 7), 475}, // NEGATE in tosa_001000_1
    {IR(60226, 4), 490}, // PAD in tosa_001000_1
    {IR(60017, 4), 463}, // POW in tosa_001000_1
    {IR(60093, 11), 476}, // RECIPROCAL in tosa_001000_1
    {IR(60149, 11), 483}, // REDUCE_ALL in tosa_001000_1
    {IR(60160, 11), 484}, // REDUCE_ANY in tosa_001000_1
    {IR(60171, 11), 485}, // REDUCE_MAX in tosa_001000_1
    {IR(60182, 11), 486}, // REDUCE_MIN in tosa_001000_1
    {IR(60193, 15), 487}, // REDUCE_PRODUCT in tosa_001000_1
    {IR(60208, 11), 488}, // REDUCE_SUM in tosa_001000_1
    {IR(60294, 8), 500}, // RESCALE in tosa_001000_1
    {IR(60230, 8), 491}, // RESHAPE in tosa_001000_1
    {IR(60282, 7), 498}, // RESIZE in tosa_001000_1
    {IR(60238, 8), 492}, // REVERSE in tosa_001000_1
    {IR(59807, 7), 443}, // RFFT2D in tosa_001000_1
    {IR(60104, 6), 477}, // RSQRT in tosa_001000_1
    {IR(60274, 8), 497}, // SCATTER in tosa_001000_1
    {IR(60114, 7), 479}, // SELECT in tosa_001000_1
    {IR(59841, 8), 447}, // SIGMOID in tosa_001000_1
    {IR(60110, 4), 478}, // SIN in tosa_001000_1
    {IR(60246, 6), 493}, // SLICE in tosa_001000_1
    {IR(60021, 4), 464}, // SUB in tosa_001000_1
    {IR(60025, 6), 465}, // TABLE in tosa_001000_1
    {IR(59849, 5), 448}, // TANH in tosa_001000_1
    {IR(60252, 5), 494}, // TILE in tosa_001000_1
    {IR(60257, 10), 495}, // TRANSPOSE in tosa_001000_1
    {IR(59814, 17), 444}, // TRANSPOSE_CONV2D in tosa_001000_1
}};

IndexRange ExtInstNameRangeForKind(spv_ext_inst_type_t type) {
  switch(type) {
    case SPV_EXT_INST_TYPE_ARM_EXPERIMENTAL_ML_OPERATIONS: return IR(0, 1);
    case SPV_EXT_INST_TYPE_ARM_MOTION_ENGINE_100: return IR(1, 3);
    case SPV_EXT_INST_TYPE_DEBUGINFO: return IR(4, 34);
    case SPV_EXT_INST_TYPE_GLSL_STD_450: return IR(38, 81);
    case SPV_EXT_INST_TYPE_NONSEMANTIC_CLSPVREFLECTION: return IR(119, 42);
    case SPV_EXT_INST_TYPE_NONSEMANTIC_DEBUGPRINTF: return IR(161, 1);
    case SPV_EXT_INST_TYPE_NONSEMANTIC_GRAPH_DEBUGINFO: return IR(162, 3);
    case SPV_EXT_INST_TYPE_NONSEMANTIC_SHADER_DEBUGINFO_100: return IR(165, 46);
    case SPV_EXT_INST_TYPE_NONSEMANTIC_VKSPREFLECTION: return IR(211, 8);
    case SPV_EXT_INST_TYPE_OPENCL_DEBUGINFO_100: return IR(219, 37);
    case SPV_EXT_INST_TYPE_OPENCL_STD: return IR(256, 162);
    case SPV_EXT_INST_TYPE_SPV_AMD_GCN_SHADER: return IR(418, 3);
    case SPV_EXT_INST_TYPE_SPV_AMD_SHADER_BALLOT: return IR(421, 4);
    case SPV_EXT_INST_TYPE_SPV_AMD_SHADER_EXPLICIT_VERTEX_PARAMETER: return IR(425, 1);
    case SPV_EXT_INST_TYPE_SPV_AMD_SHADER_TRINARY_MINMAX: return IR(426, 9);
    case SPV_EXT_INST_TYPE_TOSA_001000_1: return IR(435, 66);
    default: break;
  }
  return IR(0,0);
}

// Array of characters, referenced by IndexRanges elsewhere.
// Each IndexRange denotes a string.
static const char kStrings[] =
  "SPV_ALTERA_arbitrary_precision_fixed_point\0" // IR(0, 43)
  "SPV_ALTERA_arbitrary_precision_floating_point\0" // IR(43, 46)
  "SPV_ALTERA_arbitrary_precision_integers\0" // IR(89, 40)
  "SPV_ALTERA_blocking_pipes\0" // IR(129, 26)
  "SPV_ALTERA_fpga_argument_interfaces\0" // IR(155, 36)
  "SPV_ALTERA_fpga_buffer_location\0" // IR(191, 32)
  "SPV_ALTERA_fpga_cluster_attributes\0" // IR(223, 35)
  "SPV_ALTERA_fpga_dsp_control\0" // IR(258, 28)
  "SPV_ALTERA_fpga_invocation_pipelining_attributes\0" // IR(286, 49)
  "SPV_ALTERA_fpga_latency_control\0" // IR(335, 32)
  "SPV_ALTERA_fpga_loop_controls\0" // IR(367, 30)
  "SPV_ALTERA_fpga_memory_accesses\0" // IR(397, 32)
  "SPV_ALTERA_fpga_memory_attributes\0" // IR(429, 34)
  "SPV_ALTERA_fpga_reg\0" // IR(463, 20)
  "SPV_ALTERA_global_variable_fpga_decorations\0" // IR(483, 44)
  "SPV_ALTERA_io_pipes\0" // IR(527, 20)
  "SPV_ALTERA_loop_fuse\0" // IR(547, 21)
  "SPV_ALTERA_runtime_aligned\0" // IR(568, 27)
  "SPV_ALTERA_task_sequence\0" // IR(595, 25)
  "SPV_ALTERA_usm_storage_classes\0" // IR(620, 31)
  "SPV_AMDX_multi_level_acceleration_structure\0" // IR(651, 44)
  "SPV_AMDX_shader_enqueue\0" // IR(695, 24)
  "SPV_AMD_gcn_shader\0" // IR(719, 19)
  "SPV_AMD_gpu_shader_half_float\0" // IR(738, 30)
  "SPV_AMD_gpu_shader_half_float_fetch\0" // IR(768, 36)
  "SPV_AMD_gpu_shader_int16\0" // IR(804, 25)
  "SPV_AMD_shader_ballot\0" // IR(829, 22)
  "SPV_AMD_shader_early_and_late_fragment_tests\0" // IR(851, 45)
  "SPV_AMD_shader_explicit_vertex_parameter\0" // IR(896, 41)
  "SPV_AMD_shader_fragment_mask\0" // IR(937, 29)
  "SPV_AMD_shader_image_load_store_lod\0" // IR(966, 36)
  "SPV_AMD_shader_trinary_minmax\0" // IR(1002, 30)
  "SPV_AMD_texture_gather_bias_lod\0" // IR(1032, 32)
  "SPV_AMD_weak_linkage\0" // IR(1064, 21)
  "SPV_ARM_cooperative_matrix_layouts\0" // IR(1085, 35)
  "SPV_ARM_core_builtins\0" // IR(1120, 22)
  "SPV_ARM_graph\0" // IR(1142, 14)
  "SPV_ARM_tensors\0" // IR(1156, 16)
  "SPV_EXT_arithmetic_fence\0" // IR(1172, 25)
  "SPV_EXT_bfloat16_arithmetic\0" // IR(1197, 28)
  "SPV_EXT_cooperative_matrix_maintenance1\0" // IR(1225, 40)
  "SPV_EXT_cooperative_vector\0" // IR(1265, 27)
  "SPV_EXT_demote_to_helper_invocation\0" // IR(1292, 36)
  "SPV_EXT_descriptor_heap\0" // IR(1328, 24)
  "SPV_EXT_descriptor_indexing\0" // IR(1352, 28)
  "SPV_EXT_float8\0" // IR(1380, 15)
  "SPV_EXT_fragment_fully_covered\0" // IR(1395, 31)
  "SPV_EXT_fragment_invocation_density\0" // IR(1426, 36)
  "SPV_EXT_fragment_shader_interlock\0" // IR(1462, 34)
  "SPV_EXT_long_vector\0" // IR(1496, 20)
  "SPV_EXT_mesh_shader\0" // IR(1516, 20)
  "SPV_EXT_ocp_microscaling_types\0" // IR(1536, 31)
  "SPV_EXT_opacity_micromap\0" // IR(1567, 25)
  "SPV_EXT_optnone\0" // IR(1592, 16)
  "SPV_EXT_physical_storage_buffer\0" // IR(1608, 32)
  "SPV_EXT_relaxed_printf_string_address_space\0" // IR(1640, 44)
  "SPV_EXT_replicated_composites\0" // IR(1684, 30)
  "SPV_EXT_shader_64bit_indexing\0" // IR(1714, 30)
  "SPV_EXT_shader_atomic_float16_add\0" // IR(1744, 34)
  "SPV_EXT_shader_atomic_float_add\0" // IR(1778, 32)
  "SPV_EXT_shader_atomic_float_min_max\0" // IR(1810, 36)
  "SPV_EXT_shader_image_int64\0" // IR(1846, 27)
  "SPV_EXT_shader_invocation_reorder\0" // IR(1873, 34)
  "SPV_EXT_shader_stencil_export\0" // IR(1907, 30)
  "SPV_EXT_shader_subgroup_partitioned\0" // IR(1937, 36)
  "SPV_EXT_shader_tile_image\0" // IR(1973, 26)
  "SPV_EXT_shader_viewport_index_layer\0" // IR(1999, 36)
  "SPV_EXT_split_barrier\0" // IR(2035, 22)
  "SPV_GOOGLE_decorate_string\0" // IR(2057, 27)
  "SPV_GOOGLE_hlsl_functionality1\0" // IR(2084, 31)
  "SPV_GOOGLE_user_type\0" // IR(2115, 21)
  "SPV_INTEL_16bit_atomics\0" // IR(2136, 24)
  "SPV_INTEL_2d_block_io\0" // IR(2160, 22)
  "SPV_INTEL_arbitrary_precision_fixed_point\0" // IR(2182, 42)
  "SPV_INTEL_arbitrary_precision_floating_point\0" // IR(2224, 45)
  "SPV_INTEL_arbitrary_precision_integers\0" // IR(2269, 39)
  "SPV_INTEL_bfloat16_conversion\0" // IR(2308, 30)
  "SPV_INTEL_bindless_images\0" // IR(2338, 26)
  "SPV_INTEL_blocking_pipes\0" // IR(2364, 25)
  "SPV_INTEL_cache_controls\0" // IR(2389, 25)
  "SPV_INTEL_debug_module\0" // IR(2414, 23)
  "SPV_INTEL_device_barrier\0" // IR(2437, 25)
  "SPV_INTEL_device_side_avc_motion_estimation\0" // IR(2462, 44)
  "SPV_INTEL_float_controls2\0" // IR(2506, 26)
  "SPV_INTEL_fp_conversions\0" // IR(2532, 25)
  "SPV_INTEL_fp_fast_math_mode\0" // IR(2557, 28)
  "SPV_INTEL_fp_max_error\0" // IR(2585, 23)
  "SPV_INTEL_fpga_argument_interfaces\0" // IR(2608, 35)
  "SPV_INTEL_fpga_buffer_location\0" // IR(2643, 31)
  "SPV_INTEL_fpga_cluster_attributes\0" // IR(2674, 34)
  "SPV_INTEL_fpga_dsp_control\0" // IR(2708, 27)
  "SPV_INTEL_fpga_invocation_pipelining_attributes\0" // IR(2735, 48)
  "SPV_INTEL_fpga_latency_control\0" // IR(2783, 31)
  "SPV_INTEL_fpga_loop_controls\0" // IR(2814, 29)
  "SPV_INTEL_fpga_memory_accesses\0" // IR(2843, 31)
  "SPV_INTEL_fpga_memory_attributes\0" // IR(2874, 33)
  "SPV_INTEL_fpga_reg\0" // IR(2907, 19)
  "SPV_INTEL_function_pointers\0" // IR(2926, 28)
  "SPV_INTEL_function_variants\0" // IR(2954, 28)
  "SPV_INTEL_global_variable_fpga_decorations\0" // IR(2982, 43)
  "SPV_INTEL_global_variable_host_access\0" // IR(3025, 38)
  "SPV_INTEL_inline_assembly\0" // IR(3063, 26)
  "SPV_INTEL_int4\0" // IR(3089, 15)
  "SPV_INTEL_io_pipes\0" // IR(3104, 19)
  "SPV_INTEL_kernel_attributes\0" // IR(3123, 28)
  "SPV_INTEL_long_composites\0" // IR(3151, 26)
  "SPV_INTEL_loop_fuse\0" // IR(3177, 20)
  "SPV_INTEL_masked_gather_scatter\0" // IR(3197, 32)
  "SPV_INTEL_maximum_registers\0" // IR(3229, 28)
  "SPV_INTEL_media_block_io\0" // IR(3257, 25)
  "SPV_INTEL_memory_access_aliasing\0" // IR(3282, 33)
  "SPV_INTEL_optnone\0" // IR(3315, 18)
  "SPV_INTEL_pause\0" // IR(3333, 16)
  "SPV_INTEL_predicated_io\0" // IR(3349, 24)
  "SPV_INTEL_rounded_divide_sqrt\0" // IR(3373, 30)
  "SPV_INTEL_runtime_aligned\0" // IR(3403, 26)
  "SPV_INTEL_shader_integer_functions2\0" // IR(3429, 36)
  "SPV_INTEL_split_barrier\0" // IR(3465, 24)
  "SPV_INTEL_subgroup_bitcast_shuffle\0" // IR(3489, 35)
  "SPV_INTEL_subgroup_buffer_prefetch\0" // IR(3524, 35)
  "SPV_INTEL_subgroup_matrix_multiply_accumulate\0" // IR(3559, 46)
  "SPV_INTEL_subgroup_matrix_multiply_accumulate_float4\0" // IR(3605, 53)
  "SPV_INTEL_subgroup_matrix_multiply_accumulate_float8\0" // IR(3658, 53)
  "SPV_INTEL_subgroups\0" // IR(3711, 20)
  "SPV_INTEL_task_sequence\0" // IR(3731, 24)
  "SPV_INTEL_tensor_float32_conversion\0" // IR(3755, 36)
  "SPV_INTEL_ternary_bitwise_function\0" // IR(3791, 35)
  "SPV_INTEL_unstructured_loop_controls\0" // IR(3826, 37)
  "SPV_INTEL_usm_storage_classes\0" // IR(3863, 30)
  "SPV_INTEL_variable_length_array\0" // IR(3893, 32)
  "SPV_INTEL_vector_compute\0" // IR(3925, 25)
  "SPV_KHR_16bit_storage\0" // IR(3950, 22)
  "SPV_KHR_8bit_storage\0" // IR(3972, 21)
  "SPV_KHR_abort\0" // IR(3993, 14)
  "SPV_KHR_bfloat16\0" // IR(4007, 17)
  "SPV_KHR_bit_instructions\0" // IR(4024, 25)
  "SPV_KHR_compute_shader_derivatives\0" // IR(4049, 35)
  "SPV_KHR_constant_data\0" // IR(4084, 22)
  "SPV_KHR_cooperative_matrix\0" // IR(4106, 27)
  "SPV_KHR_device_group\0" // IR(4133, 21)
  "SPV_KHR_expect_assume\0" // IR(4154, 22)
  "SPV_KHR_float_controls\0" // IR(4176, 23)
  "SPV_KHR_float_controls2\0" // IR(4199, 24)
  "SPV_KHR_fma\0" // IR(4223, 12)
  "SPV_KHR_fragment_shader_barycentric\0" // IR(4235, 36)
  "SPV_KHR_fragment_shading_rate\0" // IR(4271, 30)
  "SPV_KHR_integer_dot_product\0" // IR(4301, 28)
  "SPV_KHR_linkonce_odr\0" // IR(4329, 21)
  "SPV_KHR_maximal_reconvergence\0" // IR(4350, 30)
  "SPV_KHR_multiview\0" // IR(4380, 18)
  "SPV_KHR_no_integer_wrap_decoration\0" // IR(4398, 35)
  "SPV_KHR_non_semantic_info\0" // IR(4433, 26)
  "SPV_KHR_opacity_micromap\0" // IR(4459, 25)
  "SPV_KHR_physical_storage_buffer\0" // IR(4484, 32)
  "SPV_KHR_poison_freeze\0" // IR(4516, 22)
  "SPV_KHR_post_depth_coverage\0" // IR(4538, 28)
  "SPV_KHR_quad_control\0" // IR(4566, 21)
  "SPV_KHR_ray_cull_mask\0" // IR(4587, 22)
  "SPV_KHR_ray_query\0" // IR(4609, 18)
  "SPV_KHR_ray_tracing\0" // IR(4627, 20)
  "SPV_KHR_ray_tracing_position_fetch\0" // IR(4647, 35)
  "SPV_KHR_relaxed_extended_instruction\0" // IR(4682, 37)
  "SPV_KHR_shader_atomic_counter_ops\0" // IR(4719, 34)
  "SPV_KHR_shader_ballot\0" // IR(4753, 22)
  "SPV_KHR_shader_clock\0" // IR(4775, 21)
  "SPV_KHR_shader_draw_parameters\0" // IR(4796, 31)
  "SPV_KHR_storage_buffer_storage_class\0" // IR(4827, 37)
  "SPV_KHR_subgroup_rotate\0" // IR(4864, 24)
  "SPV_KHR_subgroup_uniform_control_flow\0" // IR(4888, 38)
  "SPV_KHR_subgroup_vote\0" // IR(4926, 22)
  "SPV_KHR_terminate_invocation\0" // IR(4948, 29)
  "SPV_KHR_uniform_group_instructions\0" // IR(4977, 35)
  "SPV_KHR_untyped_pointers\0" // IR(5012, 25)
  "SPV_KHR_variable_pointers\0" // IR(5037, 26)
  "SPV_KHR_vulkan_memory_model\0" // IR(5063, 28)
  "SPV_KHR_workgroup_memory_explicit_layout\0" // IR(5091, 41)
  "SPV_NVX_multiview_per_view_attributes\0" // IR(5132, 38)
  "SPV_NV_bindless_texture\0" // IR(5170, 24)
  "SPV_NV_cluster_acceleration_structure\0" // IR(5194, 38)
  "SPV_NV_compute_shader_derivatives\0" // IR(5232, 34)
  "SPV_NV_cooperative_matrix\0" // IR(5266, 26)
  "SPV_NV_cooperative_matrix2\0" // IR(5292, 27)
  "SPV_NV_cooperative_matrix_decode_vector\0" // IR(5319, 40)
  "SPV_NV_cooperative_vector\0" // IR(5359, 26)
  "SPV_NV_displacement_micromap\0" // IR(5385, 29)
  "SPV_NV_fragment_shader_barycentric\0" // IR(5414, 35)
  "SPV_NV_geometry_shader_passthrough\0" // IR(5449, 35)
  "SPV_NV_linear_swept_spheres\0" // IR(5484, 28)
  "SPV_NV_mesh_shader\0" // IR(5512, 19)
  "SPV_NV_push_constant_bank\0" // IR(5531, 26)
  "SPV_NV_raw_access_chains\0" // IR(5557, 25)
  "SPV_NV_ray_tracing\0" // IR(5582, 19)
  "SPV_NV_ray_tracing_motion_blur\0" // IR(5601, 31)
  "SPV_NV_sample_mask_override_coverage\0" // IR(5632, 37)
  "SPV_NV_shader_atomic_fp16_vector\0" // IR(5669, 33)
  "SPV_NV_shader_image_footprint\0" // IR(5702, 30)
  "SPV_NV_shader_invocation_reorder\0" // IR(5732, 33)
  "SPV_NV_shader_sm_builtins\0" // IR(5765, 26)
  "SPV_NV_shader_subgroup_partitioned\0" // IR(5791, 35)
  "SPV_NV_shading_rate\0" // IR(5826, 20)
  "SPV_NV_stereo_view_rendering\0" // IR(5846, 29)
  "SPV_NV_tensor_addressing\0" // IR(5875, 25)
  "SPV_NV_viewport_array2\0" // IR(5900, 23)
  "SPV_QCOM_bfloat16_muladd\0" // IR(5923, 25)
  "SPV_QCOM_cooperative_matrix_conversion\0" // IR(5948, 39)
  "SPV_QCOM_image_processing\0" // IR(5987, 26)
  "SPV_QCOM_image_processing2\0" // IR(6013, 27)
  "SPV_QCOM_image_processing3\0" // IR(6040, 27)
  "SPV_QCOM_image_vector_read_write\0" // IR(6067, 33)
  "SPV_QCOM_multiple_wait_queues\0" // IR(6100, 30)
  "SPV_QCOM_subgroup_size\0" // IR(6130, 23)
  "SPV_QCOM_tile_shading\0" // IR(6153, 22)
  "SPV_SAMSUNG_intrinsic\0" // IR(6175, 22)
  "SPV_VALIDATOR_ignore_type_decl_unique\0" // IR(6197, 38)
  "SPV_VALVE_mixed_float_dot_product\0" // IR(6235, 34)
  "ReadOnly\0" // IR(6269, 9)
  "Kernel\0" // IR(6278, 7)
  "WriteOnly\0" // IR(6285, 10)
  "ReadWrite\0" // IR(6295, 10)
  "AccessShape2x1QCOM\0" // IR(6305, 19)
  "AccessShape3x1QCOM\0" // IR(6324, 19)
  "AccessShape4x1QCOM\0" // IR(6343, 19)
  "AccessShape2x2QCOM\0" // IR(6362, 19)
  "Logical\0" // IR(6381, 8)
  "Physical32\0" // IR(6389, 11)
  "Addresses\0" // IR(6400, 10)
  "Physical64\0" // IR(6410, 11)
  "PhysicalStorageBuffer64\0" // IR(6421, 24)
  "PhysicalStorageBuffer64EXT\0" // IR(6445, 27)
  "PhysicalStorageBufferAddresses\0" // IR(6472, 31)
  "Position\0" // IR(6503, 9)
  "Shader\0" // IR(6512, 7)
  "PointSize\0" // IR(6519, 10)
  "ClipDistance\0" // IR(6529, 13)
  "CullDistance\0" // IR(6542, 13)
  "VertexId\0" // IR(6555, 9)
  "InstanceId\0" // IR(6564, 11)
  "PrimitiveId\0" // IR(6575, 12)
  "Geometry\0" // IR(6587, 9)
  "Tessellation\0" // IR(6596, 13)
  "RayTracingNV\0" // IR(6609, 13)
  "RayTracingKHR\0" // IR(6622, 14)
  "MeshShadingNV\0" // IR(6636, 14)
  "MeshShadingEXT\0" // IR(6650, 15)
  "InvocationId\0" // IR(6665, 13)
  "Layer\0" // IR(6678, 6)
  "ShaderLayer\0" // IR(6684, 12)
  "ShaderViewportIndexLayerEXT\0" // IR(6696, 28)
  "ViewportIndex\0" // IR(6724, 14)
  "MultiViewport\0" // IR(6738, 14)
  "ShaderViewportIndex\0" // IR(6752, 20)
  "TessLevelOuter\0" // IR(6772, 15)
  "TessLevelInner\0" // IR(6787, 15)
  "TessCoord\0" // IR(6802, 10)
  "PatchVertices\0" // IR(6812, 14)
  "FragCoord\0" // IR(6826, 10)
  "PointCoord\0" // IR(6836, 11)
  "FrontFacing\0" // IR(6847, 12)
  "SampleId\0" // IR(6859, 9)
  "SampleRateShading\0" // IR(6868, 18)
  "SamplePosition\0" // IR(6886, 15)
  "SampleMask\0" // IR(6901, 11)
  "FragDepth\0" // IR(6912, 10)
  "HelperInvocation\0" // IR(6922, 17)
  "NumWorkgroups\0" // IR(6939, 14)
  "WorkgroupSize\0" // IR(6953, 14)
  "WorkgroupId\0" // IR(6967, 12)
  "LocalInvocationId\0" // IR(6979, 18)
  "GlobalInvocationId\0" // IR(6997, 19)
  "LocalInvocationIndex\0" // IR(7016, 21)
  "WorkDim\0" // IR(7037, 8)
  "GlobalSize\0" // IR(7045, 11)
  "EnqueuedWorkgroupSize\0" // IR(7056, 22)
  "GlobalOffset\0" // IR(7078, 13)
  "GlobalLinearId\0" // IR(7091, 15)
  "SubgroupSize\0" // IR(7106, 13)
  "GroupNonUniform\0" // IR(7119, 16)
  "SubgroupBallotKHR\0" // IR(7135, 18)
  "SubgroupMaxSize\0" // IR(7153, 16)
  "NumSubgroups\0" // IR(7169, 13)
  "NumEnqueuedSubgroups\0" // IR(7182, 21)
  "SubgroupId\0" // IR(7203, 11)
  "SubgroupLocalInvocationId\0" // IR(7214, 26)
  "VertexIndex\0" // IR(7240, 12)
  "InstanceIndex\0" // IR(7252, 14)
  "CoreIDARM\0" // IR(7266, 10)
  "CoreBuiltinsARM\0" // IR(7276, 16)
  "CoreCountARM\0" // IR(7292, 13)
  "CoreMaxIDARM\0" // IR(7305, 13)
  "WarpIDARM\0" // IR(7318, 10)
  "WarpMaxIDARM\0" // IR(7328, 13)
  "SubgroupEqMask\0" // IR(7341, 15)
  "SubgroupEqMaskKHR\0" // IR(7356, 18)
  "GroupNonUniformBallot\0" // IR(7374, 22)
  "SubgroupGeMask\0" // IR(7396, 15)
  "SubgroupGeMaskKHR\0" // IR(7411, 18)
  "SubgroupGtMask\0" // IR(7429, 15)
  "SubgroupGtMaskKHR\0" // IR(7444, 18)
  "SubgroupLeMask\0" // IR(7462, 15)
  "SubgroupLeMaskKHR\0" // IR(7477, 18)
  "SubgroupLtMask\0" // IR(7495, 15)
  "SubgroupLtMaskKHR\0" // IR(7510, 18)
  "BaseVertex\0" // IR(7528, 11)
  "DrawParameters\0" // IR(7539, 15)
  "BaseInstance\0" // IR(7554, 13)
  "DrawIndex\0" // IR(7567, 10)
  "PrimitiveShadingRateKHR\0" // IR(7577, 24)
  "FragmentShadingRateKHR\0" // IR(7601, 23)
  "DeviceIndex\0" // IR(7624, 12)
  "DeviceGroup\0" // IR(7636, 12)
  "ViewIndex\0" // IR(7648, 10)
  "MultiView\0" // IR(7658, 10)
  "ShadingRateKHR\0" // IR(7668, 15)
  "TileOffsetQCOM\0" // IR(7683, 15)
  "TileShadingQCOM\0" // IR(7698, 16)
  "TileDimensionQCOM\0" // IR(7714, 18)
  "TileApronSizeQCOM\0" // IR(7732, 18)
  "BaryCoordNoPerspAMD\0" // IR(7750, 20)
  "BaryCoordNoPerspCentroidAMD\0" // IR(7770, 28)
  "BaryCoordNoPerspSampleAMD\0" // IR(7798, 26)
  "BaryCoordSmoothAMD\0" // IR(7824, 19)
  "BaryCoordSmoothCentroidAMD\0" // IR(7843, 27)
  "BaryCoordSmoothSampleAMD\0" // IR(7870, 25)
  "BaryCoordPullModelAMD\0" // IR(7895, 22)
  "FragStencilRefEXT\0" // IR(7917, 18)
  "StencilExportEXT\0" // IR(7935, 17)
  "RemainingRecursionLevelsAMDX\0" // IR(7952, 29)
  "ShaderEnqueueAMDX\0" // IR(7981, 18)
  "ShaderIndexAMDX\0" // IR(7999, 16)
  "SamplerHeapEXT\0" // IR(8015, 15)
  "DescriptorHeapEXT\0" // IR(8030, 18)
  "ResourceHeapEXT\0" // IR(8048, 16)
  "HitInstanceLevelAMDX\0" // IR(8064, 21)
  "RayTracingMultiLevelAccelerationStructureAMDX\0" // IR(8085, 46)
  "ViewportMaskNV\0" // IR(8131, 15)
  "ShaderViewportMaskNV\0" // IR(8146, 21)
  "SecondaryPositionNV\0" // IR(8167, 20)
  "ShaderStereoViewNV\0" // IR(8187, 19)
  "SecondaryViewportMaskNV\0" // IR(8206, 24)
  "PositionPerViewNV\0" // IR(8230, 18)
  "PerViewAttributesNV\0" // IR(8248, 20)
  "ViewportMaskPerViewNV\0" // IR(8268, 22)
  "FullyCoveredEXT\0" // IR(8290, 16)
  "FragmentFullyCoveredEXT\0" // IR(8306, 24)
  "TaskCountNV\0" // IR(8330, 12)
  "PrimitiveCountNV\0" // IR(8342, 17)
  "PrimitiveIndicesNV\0" // IR(8359, 19)
  "ClipDistancePerViewNV\0" // IR(8378, 22)
  "CullDistancePerViewNV\0" // IR(8400, 22)
  "LayerPerViewNV\0" // IR(8422, 15)
  "MeshViewCountNV\0" // IR(8437, 16)
  "MeshViewIndicesNV\0" // IR(8453, 18)
  "BaryCoordKHR\0" // IR(8471, 13)
  "BaryCoordNV\0" // IR(8484, 12)
  "FragmentBarycentricKHR\0" // IR(8496, 23)
  "BaryCoordNoPerspKHR\0" // IR(8519, 20)
  "BaryCoordNoPerspNV\0" // IR(8539, 19)
  "FragSizeEXT\0" // IR(8558, 12)
  "FragmentSizeNV\0" // IR(8570, 15)
  "FragmentDensityEXT\0" // IR(8585, 19)
  "FragInvocationCountEXT\0" // IR(8604, 23)
  "InvocationsPerPixelNV\0" // IR(8627, 22)
  "PrimitivePointIndicesEXT\0" // IR(8649, 25)
  "PrimitiveLineIndicesEXT\0" // IR(8674, 24)
  "PrimitiveTriangleIndicesEXT\0" // IR(8698, 28)
  "CullPrimitiveEXT\0" // IR(8726, 17)
  "LaunchIdKHR\0" // IR(8743, 12)
  "LaunchIdNV\0" // IR(8755, 11)
  "LaunchSizeKHR\0" // IR(8766, 14)
  "LaunchSizeNV\0" // IR(8780, 13)
  "WorldRayOriginKHR\0" // IR(8793, 18)
  "WorldRayOriginNV\0" // IR(8811, 17)
  "WorldRayDirectionKHR\0" // IR(8828, 21)
  "WorldRayDirectionNV\0" // IR(8849, 20)
  "ObjectRayOriginKHR\0" // IR(8869, 19)
  "ObjectRayOriginNV\0" // IR(8888, 18)
  "ObjectRayDirectionKHR\0" // IR(8906, 22)
  "ObjectRayDirectionNV\0" // IR(8928, 21)
  "RayTminKHR\0" // IR(8949, 11)
  "RayTminNV\0" // IR(8960, 10)
  "RayTmaxKHR\0" // IR(8970, 11)
  "RayTmaxNV\0" // IR(8981, 10)
  "InstanceCustomIndexKHR\0" // IR(8991, 23)
  "InstanceCustomIndexNV\0" // IR(9014, 22)
  "ObjectToWorldKHR\0" // IR(9036, 17)
  "ObjectToWorldNV\0" // IR(9053, 16)
  "WorldToObjectKHR\0" // IR(9069, 17)
  "WorldToObjectNV\0" // IR(9086, 16)
  "HitTNV\0" // IR(9102, 7)
  "HitKindKHR\0" // IR(9109, 11)
  "HitKindNV\0" // IR(9120, 10)
  "CurrentRayTimeNV\0" // IR(9130, 17)
  "RayTracingMotionBlurNV\0" // IR(9147, 23)
  "HitTriangleVertexPositionsKHR\0" // IR(9170, 30)
  "RayTracingPositionFetchKHR\0" // IR(9200, 27)
  "HitMicroTriangleVertexPositionsNV\0" // IR(9227, 34)
  "RayTracingDisplacementMicromapNV\0" // IR(9261, 33)
  "HitMicroTriangleVertexBarycentricsNV\0" // IR(9294, 37)
  "IncomingRayFlagsKHR\0" // IR(9331, 20)
  "IncomingRayFlagsNV\0" // IR(9351, 19)
  "RayGeometryIndexKHR\0" // IR(9370, 20)
  "HitIsSphereNV\0" // IR(9390, 14)
  "RayTracingSpheresGeometryNV\0" // IR(9404, 28)
  "HitIsLSSNV\0" // IR(9432, 11)
  "RayTracingLinearSweptSpheresGeometryNV\0" // IR(9443, 39)
  "HitSpherePositionNV\0" // IR(9482, 20)
  "WarpsPerSMNV\0" // IR(9502, 13)
  "ShaderSMBuiltinsNV\0" // IR(9515, 19)
  "SMCountNV\0" // IR(9534, 10)
  "WarpIDNV\0" // IR(9544, 9)
  "SMIDNV\0" // IR(9553, 7)
  "HitLSSPositionsNV\0" // IR(9560, 18)
  "HitKindFrontFacingMicroTriangleNV\0" // IR(9578, 34)
  "HitKindBackFacingMicroTriangleNV\0" // IR(9612, 33)
  "HitSphereRadiusNV\0" // IR(9645, 18)
  "HitLSSRadiiNV\0" // IR(9663, 14)
  "ClusterIDNV\0" // IR(9677, 12)
  "RayTracingClusterAccelerationStructureNV\0" // IR(9689, 41)
  "CullMaskKHR\0" // IR(9730, 12)
  "RayCullMaskKHR\0" // IR(9742, 15)
  "DeviceBarrierExecutionValidINTEL\0" // IR(9757, 33)
  "DeviceBarrierValidINTEL\0" // IR(9790, 24)
  "DeviceBarrierINTEL\0" // IR(9814, 19)
  "Matrix\0" // IR(9833, 7)
  "Linkage\0" // IR(9840, 8)
  "Vector16\0" // IR(9848, 9)
  "Float16Buffer\0" // IR(9857, 14)
  "Float16\0" // IR(9871, 8)
  "Float64\0" // IR(9879, 8)
  "Int64\0" // IR(9887, 6)
  "Int64Atomics\0" // IR(9893, 13)
  "ImageBasic\0" // IR(9906, 11)
  "ImageReadWrite\0" // IR(9917, 15)
  "ImageMipmap\0" // IR(9932, 12)
  "Pipes\0" // IR(9944, 6)
  "Groups\0" // IR(9950, 7)
  "DeviceEnqueue\0" // IR(9957, 14)
  "LiteralSampler\0" // IR(9971, 15)
  "AtomicStorage\0" // IR(9986, 14)
  "Int16\0" // IR(10000, 6)
  "TessellationPointSize\0" // IR(10006, 22)
  "GeometryPointSize\0" // IR(10028, 18)
  "ImageGatherExtended\0" // IR(10046, 20)
  "StorageImageMultisample\0" // IR(10066, 24)
  "UniformBufferArrayDynamicIndexing\0" // IR(10090, 34)
  "SampledImageArrayDynamicIndexing\0" // IR(10124, 33)
  "StorageBufferArrayDynamicIndexing\0" // IR(10157, 34)
  "StorageImageArrayDynamicIndexing\0" // IR(10191, 33)
  "ImageCubeArray\0" // IR(10224, 15)
  "SampledCubeArray\0" // IR(10239, 17)
  "ImageRect\0" // IR(10256, 10)
  "SampledRect\0" // IR(10266, 12)
  "GenericPointer\0" // IR(10278, 15)
  "Int8\0" // IR(10293, 5)
  "InputAttachment\0" // IR(10298, 16)
  "SparseResidency\0" // IR(10314, 16)
  "MinLod\0" // IR(10330, 7)
  "Sampled1D\0" // IR(10337, 10)
  "Image1D\0" // IR(10347, 8)
  "SampledBuffer\0" // IR(10355, 14)
  "ImageBuffer\0" // IR(10369, 12)
  "ImageMSArray\0" // IR(10381, 13)
  "StorageImageExtendedFormats\0" // IR(10394, 28)
  "ImageQuery\0" // IR(10422, 11)
  "DerivativeControl\0" // IR(10433, 18)
  "InterpolationFunction\0" // IR(10451, 22)
  "TransformFeedback\0" // IR(10473, 18)
  "GeometryStreams\0" // IR(10491, 16)
  "StorageImageReadWithoutFormat\0" // IR(10507, 30)
  "StorageImageWriteWithoutFormat\0" // IR(10537, 31)
  "SubgroupDispatch\0" // IR(10568, 17)
  "NamedBarrier\0" // IR(10585, 13)
  "PipeStorage\0" // IR(10598, 12)
  "GroupNonUniformVote\0" // IR(10610, 20)
  "GroupNonUniformArithmetic\0" // IR(10630, 26)
  "GroupNonUniformShuffle\0" // IR(10656, 23)
  "GroupNonUniformShuffleRelative\0" // IR(10679, 31)
  "GroupNonUniformClustered\0" // IR(10710, 25)
  "GroupNonUniformQuad\0" // IR(10735, 20)
  "UniformDecoration\0" // IR(10755, 18)
  "TileImageColorReadAccessEXT\0" // IR(10773, 28)
  "TileImageDepthReadAccessEXT\0" // IR(10801, 28)
  "TileImageStencilReadAccessEXT\0" // IR(10829, 30)
  "TensorsARM\0" // IR(10859, 11)
  "StorageTensorArrayDynamicIndexingARM\0" // IR(10870, 37)
  "StorageTensorArrayNonUniformIndexingARM\0" // IR(10907, 40)
  "GraphARM\0" // IR(10947, 9)
  "CooperativeMatrixLayoutsARM\0" // IR(10956, 28)
  "Float8EXT\0" // IR(10984, 10)
  "Float8CooperativeMatrixEXT\0" // IR(10994, 27)
  "CooperativeMatrixKHR\0" // IR(11021, 21)
  "Float6EXT\0" // IR(11042, 10)
  "Float4EXT\0" // IR(11052, 10)
  "Float8UnsignedE8M0EXT\0" // IR(11062, 22)
  "MXInt8EXT\0" // IR(11084, 10)
  "BitcastExtractEXT\0" // IR(11094, 18)
  "WorkgroupMemoryExplicitLayoutKHR\0" // IR(11112, 33)
  "WorkgroupMemoryExplicitLayout8BitAccessKHR\0" // IR(11145, 43)
  "WorkgroupMemoryExplicitLayout16BitAccessKHR\0" // IR(11188, 44)
  "SubgroupVoteKHR\0" // IR(11232, 16)
  "StorageBuffer16BitAccess\0" // IR(11248, 25)
  "StorageUniformBufferBlock16\0" // IR(11273, 28)
  "UniformAndStorageBuffer16BitAccess\0" // IR(11301, 35)
  "StorageUniform16\0" // IR(11336, 17)
  "StoragePushConstant16\0" // IR(11353, 22)
  "StorageInputOutput16\0" // IR(11375, 21)
  "VariablePointersStorageBuffer\0" // IR(11396, 30)
  "VariablePointers\0" // IR(11426, 17)
  "AtomicStorageOps\0" // IR(11443, 17)
  "SampleMaskPostDepthCoverage\0" // IR(11460, 28)
  "StorageBuffer8BitAccess\0" // IR(11488, 24)
  "UniformAndStorageBuffer8BitAccess\0" // IR(11512, 34)
  "StoragePushConstant8\0" // IR(11546, 21)
  "DenormPreserve\0" // IR(11567, 15)
  "DenormFlushToZero\0" // IR(11582, 18)
  "SignedZeroInfNanPreserve\0" // IR(11600, 25)
  "RoundingModeRTE\0" // IR(11625, 16)
  "RoundingModeRTZ\0" // IR(11641, 16)
  "RayQueryProvisionalKHR\0" // IR(11657, 23)
  "RayQueryKHR\0" // IR(11680, 12)
  "UntypedPointersKHR\0" // IR(11692, 19)
  "RayTraversalPrimitiveCullingKHR\0" // IR(11711, 32)
  "TextureSampleWeightedQCOM\0" // IR(11743, 26)
  "TextureBoxFilterQCOM\0" // IR(11769, 21)
  "TextureBlockMatchQCOM\0" // IR(11790, 22)
  "CooperativeMatrixConversionQCOM\0" // IR(11812, 32)
  "TextureBlockMatch2QCOM\0" // IR(11844, 23)
  "BFloat16MulAddQCOM\0" // IR(11867, 19)
  "SubgroupSizeQCOM\0" // IR(11886, 17)
  "VectorImageOperationsQCOM\0" // IR(11903, 26)
  "MultipleWaitQueuesQCOM\0" // IR(11929, 23)
  "ImageGatherLinearQCOM\0" // IR(11952, 22)
  "ImageGatherExtendedModesQCOM\0" // IR(11974, 29)
  "Float16ImageAMD\0" // IR(12003, 16)
  "ImageGatherBiasLodAMD\0" // IR(12019, 22)
  "FragmentMaskAMD\0" // IR(12041, 16)
  "ImageReadWriteLodAMD\0" // IR(12057, 21)
  "Int64ImageEXT\0" // IR(12078, 14)
  "ShaderClockKHR\0" // IR(12092, 15)
  "QuadControlKHR\0" // IR(12107, 15)
  "Int4TypeINTEL\0" // IR(12122, 14)
  "Int4CooperativeMatrixINTEL\0" // IR(12136, 27)
  "BFloat16TypeKHR\0" // IR(12163, 16)
  "BFloat16DotProductKHR\0" // IR(12179, 22)
  "BFloat16CooperativeMatrixKHR\0" // IR(12201, 29)
  "AbortKHR\0" // IR(12230, 9)
  "ConstantDataKHR\0" // IR(12239, 16)
  "PoisonFreezeKHR\0" // IR(12255, 16)
  "WeakLinkageAMD\0" // IR(12271, 15)
  "RayQueryMultiLevelAccelerationStructureAMDX\0" // IR(12286, 44)
  "SampleMaskOverrideCoverageNV\0" // IR(12330, 29)
  "GeometryShaderPassthroughNV\0" // IR(12359, 28)
  "ShaderViewportIndexLayerNV\0" // IR(12387, 27)
  "ImageFootprintNV\0" // IR(12414, 17)
  "FragmentBarycentricNV\0" // IR(12431, 22)
  "ComputeDerivativeGroupQuadsKHR\0" // IR(12453, 31)
  "ComputeDerivativeGroupQuadsNV\0" // IR(12484, 30)
  "ShadingRateNV\0" // IR(12514, 14)
  "GroupNonUniformPartitionedEXT\0" // IR(12528, 30)
  "GroupNonUniformPartitionedNV\0" // IR(12558, 29)
  "ShaderNonUniform\0" // IR(12587, 17)
  "ShaderNonUniformEXT\0" // IR(12604, 20)
  "RuntimeDescriptorArray\0" // IR(12624, 23)
  "RuntimeDescriptorArrayEXT\0" // IR(12647, 26)
  "InputAttachmentArrayDynamicIndexing\0" // IR(12673, 36)
  "InputAttachmentArrayDynamicIndexingEXT\0" // IR(12709, 39)
  "UniformTexelBufferArrayDynamicIndexing\0" // IR(12748, 39)
  "UniformTexelBufferArrayDynamicIndexingEXT\0" // IR(12787, 42)
  "StorageTexelBufferArrayDynamicIndexing\0" // IR(12829, 39)
  "StorageTexelBufferArrayDynamicIndexingEXT\0" // IR(12868, 42)
  "UniformBufferArrayNonUniformIndexing\0" // IR(12910, 37)
  "UniformBufferArrayNonUniformIndexingEXT\0" // IR(12947, 40)
  "SampledImageArrayNonUniformIndexing\0" // IR(12987, 36)
  "SampledImageArrayNonUniformIndexingEXT\0" // IR(13023, 39)
  "StorageBufferArrayNonUniformIndexing\0" // IR(13062, 37)
  "StorageBufferArrayNonUniformIndexingEXT\0" // IR(13099, 40)
  "StorageImageArrayNonUniformIndexing\0" // IR(13139, 36)
  "StorageImageArrayNonUniformIndexingEXT\0" // IR(13175, 39)
  "InputAttachmentArrayNonUniformIndexing\0" // IR(13214, 39)
  "InputAttachmentArrayNonUniformIndexingEXT\0" // IR(13253, 42)
  "UniformTexelBufferArrayNonUniformIndexing\0" // IR(13295, 42)
  "UniformTexelBufferArrayNonUniformIndexingEXT\0" // IR(13337, 45)
  "StorageTexelBufferArrayNonUniformIndexing\0" // IR(13382, 42)
  "StorageTexelBufferArrayNonUniformIndexingEXT\0" // IR(13424, 45)
  "VulkanMemoryModel\0" // IR(13469, 18)
  "VulkanMemoryModelKHR\0" // IR(13487, 21)
  "VulkanMemoryModelDeviceScope\0" // IR(13508, 29)
  "VulkanMemoryModelDeviceScopeKHR\0" // IR(13537, 32)
  "PhysicalStorageBufferAddressesEXT\0" // IR(13569, 34)
  "ComputeDerivativeGroupLinearKHR\0" // IR(13603, 32)
  "ComputeDerivativeGroupLinearNV\0" // IR(13635, 31)
  "RayTracingProvisionalKHR\0" // IR(13666, 25)
  "CooperativeMatrixNV\0" // IR(13691, 20)
  "FragmentShaderSampleInterlockEXT\0" // IR(13711, 33)
  "FragmentShaderShadingRateInterlockEXT\0" // IR(13744, 38)
  "FragmentShaderPixelInterlockEXT\0" // IR(13782, 32)
  "DemoteToHelperInvocation\0" // IR(13814, 25)
  "DemoteToHelperInvocationEXT\0" // IR(13839, 28)
  "DisplacementMicromapNV\0" // IR(13867, 23)
  "RayTracingOpacityMicromapKHR\0" // IR(13890, 29)
  "RayTracingOpacityMicromapEXT\0" // IR(13919, 29)
  "ShaderInvocationReorderNV\0" // IR(13948, 26)
  "ShaderInvocationReorderEXT\0" // IR(13974, 27)
  "BindlessTextureNV\0" // IR(14001, 18)
  "RayQueryPositionFetchKHR\0" // IR(14019, 25)
  "CooperativeVectorNV\0" // IR(14044, 20)
  "AtomicFloat16VectorNV\0" // IR(14064, 22)
  "RawAccessChainsNV\0" // IR(14086, 18)
  "PushConstantBanksNV\0" // IR(14104, 20)
  "LongVectorEXT\0" // IR(14124, 14)
  "Shader64BitIndexingEXT\0" // IR(14138, 23)
  "CooperativeMatrixConversionsEXT\0" // IR(14161, 32)
  "CooperativeMatrixReductionsEXT\0" // IR(14193, 31)
  "CooperativeMatrixReductionsNV\0" // IR(14224, 30)
  "CooperativeMatrixConversionsNV\0" // IR(14254, 31)
  "CooperativeMatrixPerElementOperationsEXT\0" // IR(14285, 41)
  "CooperativeMatrixPerElementOperationsNV\0" // IR(14326, 40)
  "CooperativeMatrixTensorAddressingNV\0" // IR(14366, 36)
  "CooperativeMatrixBlockLoadsNV\0" // IR(14402, 30)
  "CooperativeVectorTrainingNV\0" // IR(14432, 28)
  "CooperativeMatrixGetCoordinateEXT\0" // IR(14460, 34)
  "TensorAddressingNV\0" // IR(14494, 19)
  "CooperativeMatrixDecodeVectorNV\0" // IR(14513, 32)
  "CooperativeVectorEXT\0" // IR(14545, 21)
  "CooperativeVectorTrainingEXT\0" // IR(14566, 29)
  "SubgroupShuffleINTEL\0" // IR(14595, 21)
  "SubgroupBufferBlockIOINTEL\0" // IR(14616, 27)
  "SubgroupImageBlockIOINTEL\0" // IR(14643, 26)
  "SubgroupImageMediaBlockIOINTEL\0" // IR(14669, 31)
  "RoundToInfinityINTEL\0" // IR(14700, 21)
  "FloatingPointModeINTEL\0" // IR(14721, 23)
  "IntegerFunctions2INTEL\0" // IR(14744, 23)
  "FunctionPointersINTEL\0" // IR(14767, 22)
  "IndirectReferencesINTEL\0" // IR(14789, 24)
  "AsmINTEL\0" // IR(14813, 9)
  "AtomicFloat32MinMaxEXT\0" // IR(14822, 23)
  "AtomicFloat64MinMaxEXT\0" // IR(14845, 23)
  "AtomicFloat16MinMaxEXT\0" // IR(14868, 23)
  "VectorComputeINTEL\0" // IR(14891, 19)
  "VectorAnyINTEL\0" // IR(14910, 15)
  "ExpectAssumeKHR\0" // IR(14925, 16)
  "SubgroupAvcMotionEstimationINTEL\0" // IR(14941, 33)
  "SubgroupAvcMotionEstimationIntraINTEL\0" // IR(14974, 38)
  "SubgroupAvcMotionEstimationChromaINTEL\0" // IR(15012, 39)
  "VariableLengthArrayINTEL\0" // IR(15051, 25)
  "FunctionFloatControlINTEL\0" // IR(15076, 26)
  "FPGAMemoryAttributesALTERA\0" // IR(15102, 27)
  "FPGAMemoryAttributesINTEL\0" // IR(15129, 26)
  "FPFastMathModeINTEL\0" // IR(15155, 20)
  "ArbitraryPrecisionIntegersALTERA\0" // IR(15175, 33)
  "ArbitraryPrecisionIntegersINTEL\0" // IR(15208, 32)
  "ArbitraryPrecisionFloatingPointALTERA\0" // IR(15240, 38)
  "ArbitraryPrecisionFloatingPointINTEL\0" // IR(15278, 37)
  "UnstructuredLoopControlsINTEL\0" // IR(15315, 30)
  "FPGALoopControlsALTERA\0" // IR(15345, 23)
  "FPGALoopControlsINTEL\0" // IR(15368, 22)
  "KernelAttributesINTEL\0" // IR(15390, 22)
  "FPGAKernelAttributesINTEL\0" // IR(15412, 26)
  "FPGAMemoryAccessesALTERA\0" // IR(15438, 25)
  "FPGAMemoryAccessesINTEL\0" // IR(15463, 24)
  "FPGAClusterAttributesALTERA\0" // IR(15487, 28)
  "FPGAClusterAttributesINTEL\0" // IR(15515, 27)
  "LoopFuseALTERA\0" // IR(15542, 15)
  "LoopFuseINTEL\0" // IR(15557, 14)
  "FPGADSPControlALTERA\0" // IR(15571, 21)
  "FPGADSPControlINTEL\0" // IR(15592, 20)
  "MemoryAccessAliasingINTEL\0" // IR(15612, 26)
  "FPGAInvocationPipeliningAttributesALTERA\0" // IR(15638, 41)
  "FPGAInvocationPipeliningAttributesINTEL\0" // IR(15679, 40)
  "FPGABufferLocationALTERA\0" // IR(15719, 25)
  "FPGABufferLocationINTEL\0" // IR(15744, 24)
  "ArbitraryPrecisionFixedPointALTERA\0" // IR(15768, 35)
  "ArbitraryPrecisionFixedPointINTEL\0" // IR(15803, 34)
  "USMStorageClassesALTERA\0" // IR(15837, 24)
  "USMStorageClassesINTEL\0" // IR(15861, 23)
  "RuntimeAlignedAttributeALTERA\0" // IR(15884, 30)
  "RuntimeAlignedAttributeINTEL\0" // IR(15914, 29)
  "IOPipesALTERA\0" // IR(15943, 14)
  "IOPipesINTEL\0" // IR(15957, 13)
  "BlockingPipesALTERA\0" // IR(15970, 20)
  "BlockingPipesINTEL\0" // IR(15990, 19)
  "FPGARegALTERA\0" // IR(16009, 14)
  "FPGARegINTEL\0" // IR(16023, 13)
  "DotProductInputAll\0" // IR(16036, 19)
  "DotProductInputAllKHR\0" // IR(16055, 22)
  "DotProductInput4x8Bit\0" // IR(16077, 22)
  "DotProductInput4x8BitKHR\0" // IR(16099, 25)
  "DotProductInput4x8BitPacked\0" // IR(16124, 28)
  "DotProductInput4x8BitPackedKHR\0" // IR(16152, 31)
  "DotProduct\0" // IR(16183, 11)
  "DotProductKHR\0" // IR(16194, 14)
  "ReplicatedCompositesEXT\0" // IR(16208, 24)
  "BitInstructions\0" // IR(16232, 16)
  "GroupNonUniformRotateKHR\0" // IR(16248, 25)
  "FloatControls2\0" // IR(16273, 15)
  "FMAKHR\0" // IR(16288, 7)
  "RayTracingOpacityMicromapExecutionModeKHR\0" // IR(16295, 42)
  "AtomicFloat32AddEXT\0" // IR(16337, 20)
  "AtomicFloat64AddEXT\0" // IR(16357, 20)
  "LongCompositesINTEL\0" // IR(16377, 20)
  "OptNoneEXT\0" // IR(16397, 11)
  "OptNoneINTEL\0" // IR(16408, 13)
  "AtomicFloat16AddEXT\0" // IR(16421, 20)
  "DebugInfoModuleINTEL\0" // IR(16441, 21)
  "BFloat16ConversionINTEL\0" // IR(16462, 24)
  "SplitBarrierEXT\0" // IR(16486, 16)
  "SplitBarrierINTEL\0" // IR(16502, 18)
  "ArithmeticFenceEXT\0" // IR(16520, 19)
  "FPGAClusterAttributesV2ALTERA\0" // IR(16539, 30)
  "FPGAClusterAttributesV2INTEL\0" // IR(16569, 29)
  "FPGAKernelAttributesv2INTEL\0" // IR(16598, 28)
  "TaskSequenceALTERA\0" // IR(16626, 19)
  "TaskSequenceINTEL\0" // IR(16645, 18)
  "FPMaxErrorINTEL\0" // IR(16663, 16)
  "FPGALatencyControlALTERA\0" // IR(16679, 25)
  "FPGALatencyControlINTEL\0" // IR(16704, 24)
  "FPGAArgumentInterfacesALTERA\0" // IR(16728, 29)
  "FPGAArgumentInterfacesINTEL\0" // IR(16757, 28)
  "GlobalVariableHostAccessINTEL\0" // IR(16785, 30)
  "GlobalVariableFPGADecorationsALTERA\0" // IR(16815, 36)
  "GlobalVariableFPGADecorationsINTEL\0" // IR(16851, 35)
  "SubgroupBitcastShuffleINTEL\0" // IR(16886, 28)
  "Float8MatrixMultiplyAccumulateINTEL\0" // IR(16914, 36)
  "Float4MatrixMultiplyAccumulateINTEL\0" // IR(16950, 36)
  "FloatConversionsFToFINTEL\0" // IR(16986, 26)
  "FloatConversionsFToSINTEL\0" // IR(17012, 26)
  "SubgroupBufferPrefetchINTEL\0" // IR(17038, 28)
  "BFloat16ArithmeticEXT\0" // IR(17066, 22)
  "Subgroup2DBlockIOINTEL\0" // IR(17088, 23)
  "Subgroup2DBlockTransformINTEL\0" // IR(17111, 30)
  "Subgroup2DBlockTransposeINTEL\0" // IR(17141, 30)
  "SubgroupMatrixMultiplyAccumulateINTEL\0" // IR(17171, 38)
  "TernaryBitwiseFunctionINTEL\0" // IR(17209, 28)
  "UntypedVariableLengthArrayINTEL\0" // IR(17237, 32)
  "SpecConditionalINTEL\0" // IR(17269, 21)
  "FunctionVariantsINTEL\0" // IR(17290, 22)
  "AtomicBFloat16AddINTEL\0" // IR(17312, 23)
  "AtomicBFloat16MinMaxINTEL\0" // IR(17335, 26)
  "PredicatedIOINTEL\0" // IR(17361, 18)
  "AtomicInt16CompareExchangeINTEL\0" // IR(17379, 32)
  "Int16AtomicsINTEL\0" // IR(17411, 18)
  "AtomicBFloat16LoadStoreINTEL\0" // IR(17429, 29)
  "RoundedDivideSqrtINTEL\0" // IR(17458, 23)
  "PauseINTEL\0" // IR(17481, 11)
  "GroupUniformArithmeticKHR\0" // IR(17492, 26)
  "TensorFloat32RoundingINTEL\0" // IR(17518, 27)
  "MaskedGatherScatterINTEL\0" // IR(17545, 25)
  "CacheControlsINTEL\0" // IR(17570, 19)
  "RegisterLimitsINTEL\0" // IR(17589, 20)
  "BindlessImagesINTEL\0" // IR(17609, 20)
  "DotProductFloat16AccFloat32VALVE\0" // IR(17629, 33)
  "DotProductFloat16AccFloat16VALVE\0" // IR(17662, 33)
  "DotProductBFloat16AccVALVE\0" // IR(17695, 27)
  "DotProductFloat8AccFloat32VALVE\0" // IR(17722, 32)
  "IntrinsicSAMSUNG\0" // IR(17754, 17)
  "Unspecified\0" // IR(17771, 12)
  "Address\0" // IR(17783, 8)
  "Boolean\0" // IR(17791, 8)
  "Float\0" // IR(17799, 6)
  "Signed\0" // IR(17805, 7)
  "SignedChar\0" // IR(17812, 11)
  "Unsigned\0" // IR(17823, 9)
  "UnsignedChar\0" // IR(17832, 13)
  "Class\0" // IR(17845, 6)
  "Structure\0" // IR(17851, 10)
  "Union\0" // IR(17861, 6)
  "ImportedModule\0" // IR(17867, 15)
  "ImportedDeclaration\0" // IR(17882, 20)
  "None\0" // IR(17902, 5)
  "FlagIsProtected\0" // IR(17907, 16)
  "FlagIsPrivate\0" // IR(17923, 14)
  "FlagIsPublic\0" // IR(17937, 13)
  "FlagIsLocal\0" // IR(17950, 12)
  "FlagIsDefinition\0" // IR(17962, 17)
  "FlagFwdDecl\0" // IR(17979, 12)
  "FlagArtificial\0" // IR(17991, 15)
  "FlagExplicit\0" // IR(18006, 13)
  "FlagPrototyped\0" // IR(18019, 15)
  "FlagObjectPointer\0" // IR(18034, 18)
  "FlagStaticMember\0" // IR(18052, 17)
  "FlagIndirectVariable\0" // IR(18069, 21)
  "FlagLValueReference\0" // IR(18090, 20)
  "FlagRValueReference\0" // IR(18110, 20)
  "FlagIsOptimized\0" // IR(18130, 16)
  "FlagIsEnumClass\0" // IR(18146, 16)
  "FlagTypePassByValue\0" // IR(18162, 20)
  "FlagTypePassByReference\0" // IR(18182, 24)
  "Deref\0" // IR(18206, 6)
  "Plus\0" // IR(18212, 5)
  "Minus\0" // IR(18217, 6)
  "SPV_OPERAND_TYPE_LITERAL_INTEGER\0" // IR(18223, 33)
  "PlusUconst\0" // IR(18256, 11)
  "BitPiece\0" // IR(18267, 9)
  "Swap\0" // IR(18276, 5)
  "Xderef\0" // IR(18281, 7)
  "StackValue\0" // IR(18288, 11)
  "Constu\0" // IR(18299, 7)
  "Fragment\0" // IR(18306, 9)
  "ConstType\0" // IR(18315, 10)
  "VolatileType\0" // IR(18325, 13)
  "RestrictType\0" // IR(18338, 13)
  "AtomicType\0" // IR(18351, 11)
  "Float16EXT\0" // IR(18362, 11)
  "Float16NV\0" // IR(18373, 10)
  "Float32EXT\0" // IR(18383, 11)
  "Float32NV\0" // IR(18394, 10)
  "Float64EXT\0" // IR(18404, 11)
  "Float64NV\0" // IR(18415, 10)
  "SignedInt8EXT\0" // IR(18425, 14)
  "SignedInt8NV\0" // IR(18439, 13)
  "SignedInt16EXT\0" // IR(18452, 15)
  "SignedInt16NV\0" // IR(18467, 14)
  "SignedInt32EXT\0" // IR(18481, 15)
  "SignedInt32NV\0" // IR(18496, 14)
  "SignedInt64EXT\0" // IR(18510, 15)
  "SignedInt64NV\0" // IR(18525, 14)
  "UnsignedInt8EXT\0" // IR(18539, 16)
  "UnsignedInt8NV\0" // IR(18555, 15)
  "UnsignedInt16EXT\0" // IR(18570, 17)
  "UnsignedInt16NV\0" // IR(18587, 16)
  "UnsignedInt32EXT\0" // IR(18603, 17)
  "UnsignedInt32NV\0" // IR(18620, 16)
  "UnsignedInt64EXT\0" // IR(18636, 17)
  "UnsignedInt64NV\0" // IR(18653, 16)
  "SignedInt8PackedEXT\0" // IR(18669, 20)
  "SignedInt8PackedNV\0" // IR(18689, 19)
  "UnsignedInt8PackedEXT\0" // IR(18708, 22)
  "UnsignedInt8PackedNV\0" // IR(18730, 21)
  "FloatE4M3EXT\0" // IR(18751, 13)
  "FloatE4M3NV\0" // IR(18764, 12)
  "FloatE5M2EXT\0" // IR(18776, 13)
  "FloatE5M2NV\0" // IR(18789, 12)
  "RowMajorKHR\0" // IR(18801, 12)
  "ColumnMajorKHR\0" // IR(18813, 15)
  "RowBlockedInterleavedARM\0" // IR(18828, 25)
  "ColumnBlockedInterleavedARM\0" // IR(18853, 28)
  "NoneKHR\0" // IR(18881, 8)
  "MatrixASignedComponentsKHR\0" // IR(18889, 27)
  "MatrixBSignedComponentsKHR\0" // IR(18916, 27)
  "MatrixCSignedComponentsKHR\0" // IR(18943, 27)
  "MatrixResultSignedComponentsKHR\0" // IR(18970, 32)
  "SaturatingAccumulationKHR\0" // IR(19002, 26)
  "Row\0" // IR(19028, 4)
  "Column\0" // IR(19032, 7)
  "2x2\0" // IR(19039, 4)
  "MatrixAKHR\0" // IR(19043, 11)
  "MatrixBKHR\0" // IR(19054, 11)
  "MatrixAccumulatorKHR\0" // IR(19065, 21)
  "RowMajorEXT\0" // IR(19086, 12)
  "RowMajorNV\0" // IR(19098, 11)
  "ColumnMajorEXT\0" // IR(19109, 15)
  "ColumnMajorNV\0" // IR(19124, 14)
  "InferencingOptimalEXT\0" // IR(19138, 22)
  "InferencingOptimalNV\0" // IR(19160, 21)
  "TrainingOptimalEXT\0" // IR(19181, 19)
  "TrainingOptimalNV\0" // IR(19200, 18)
  "RelaxedPrecision\0" // IR(19218, 17)
  "SpecId\0" // IR(19235, 7)
  "Block\0" // IR(19242, 6)
  "BufferBlock\0" // IR(19248, 12)
  "RowMajor\0" // IR(19260, 9)
  "ColMajor\0" // IR(19269, 9)
  "ArrayStride\0" // IR(19278, 12)
  "MatrixStride\0" // IR(19290, 13)
  "GLSLShared\0" // IR(19303, 11)
  "GLSLPacked\0" // IR(19314, 11)
  "CPacked\0" // IR(19325, 8)
  "SPV_OPERAND_TYPE_BUILT_IN\0" // IR(19333, 26)
  "BuiltIn\0" // IR(19359, 8)
  "NoPerspective\0" // IR(19367, 14)
  "Flat\0" // IR(19381, 5)
  "Patch\0" // IR(19386, 6)
  "Centroid\0" // IR(19392, 9)
  "Sample\0" // IR(19401, 7)
  "Invariant\0" // IR(19408, 10)
  "Restrict\0" // IR(19418, 9)
  "Aliased\0" // IR(19427, 8)
  "Volatile\0" // IR(19435, 9)
  "Constant\0" // IR(19444, 9)
  "Coherent\0" // IR(19453, 9)
  "NonWritable\0" // IR(19462, 12)
  "NonReadable\0" // IR(19474, 12)
  "Uniform\0" // IR(19486, 8)
  "SPV_OPERAND_TYPE_SCOPE_ID\0" // IR(19494, 26)
  "UniformId\0" // IR(19520, 10)
  "SaturatedConversion\0" // IR(19530, 20)
  "Stream\0" // IR(19550, 7)
  "Location\0" // IR(19557, 9)
  "Component\0" // IR(19566, 10)
  "Index\0" // IR(19576, 6)
  "Binding\0" // IR(19582, 8)
  "DescriptorSet\0" // IR(19590, 14)
  "Offset\0" // IR(19604, 7)
  "XfbBuffer\0" // IR(19611, 10)
  "XfbStride\0" // IR(19621, 10)
  "SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE\0" // IR(19631, 46)
  "FuncParamAttr\0" // IR(19677, 14)
  "SPV_OPERAND_TYPE_FP_ROUNDING_MODE\0" // IR(19691, 34)
  "FPRoundingMode\0" // IR(19725, 15)
  "SPV_OPERAND_TYPE_FP_FAST_MATH_MODE\0" // IR(19740, 35)
  "FPFastMathMode\0" // IR(19775, 15)
  "SPV_OPERAND_TYPE_LITERAL_STRING\0" // IR(19790, 32)
  "SPV_OPERAND_TYPE_LINKAGE_TYPE\0" // IR(19822, 30)
  "LinkageAttributes\0" // IR(19852, 18)
  "NoContraction\0" // IR(19870, 14)
  "InputAttachmentIndex\0" // IR(19884, 21)
  "Alignment\0" // IR(19905, 10)
  "MaxByteOffset\0" // IR(19915, 14)
  "SPV_OPERAND_TYPE_ID\0" // IR(19929, 20)
  "AlignmentId\0" // IR(19949, 12)
  "MaxByteOffsetId\0" // IR(19961, 16)
  "SaturatedToLargestFloat8NormalConversionEXT\0" // IR(19977, 44)
  "NoSignedWrap\0" // IR(20021, 13)
  "NoUnsignedWrap\0" // IR(20034, 15)
  "WeightTextureQCOM\0" // IR(20049, 18)
  "BlockMatchTextureQCOM\0" // IR(20067, 22)
  "BlockMatchSamplerQCOM\0" // IR(20089, 22)
  "ExplicitInterpAMD\0" // IR(20111, 18)
  "NodeSharesPayloadLimitsWithAMDX\0" // IR(20129, 32)
  "NodeMaxPayloadsAMDX\0" // IR(20161, 20)
  "TrackFinishWritingAMDX\0" // IR(20181, 23)
  "PayloadNodeNameAMDX\0" // IR(20204, 20)
  "PayloadNodeBaseIndexAMDX\0" // IR(20224, 25)
  "PayloadNodeSparseArrayAMDX\0" // IR(20249, 27)
  "PayloadNodeArraySizeAMDX\0" // IR(20276, 25)
  "PayloadDispatchIndirectAMDX\0" // IR(20301, 28)
  "ArrayStrideIdEXT\0" // IR(20329, 17)
  "OffsetIdEXT\0" // IR(20346, 12)
  "UTFEncodedKHR\0" // IR(20358, 14)
  "OverrideCoverageNV\0" // IR(20372, 19)
  "PassthroughNV\0" // IR(20391, 14)
  "ViewportRelativeNV\0" // IR(20405, 19)
  "SecondaryViewportRelativeNV\0" // IR(20424, 28)
  "PerPrimitiveEXT\0" // IR(20452, 16)
  "PerPrimitiveNV\0" // IR(20468, 15)
  "PerViewNV\0" // IR(20483, 10)
  "PerTaskNV\0" // IR(20493, 10)
  "PerVertexKHR\0" // IR(20503, 13)
  "PerVertexNV\0" // IR(20516, 12)
  "NonUniform\0" // IR(20528, 11)
  "NonUniformEXT\0" // IR(20539, 14)
  "RestrictPointer\0" // IR(20553, 16)
  "RestrictPointerEXT\0" // IR(20569, 19)
  "AliasedPointer\0" // IR(20588, 15)
  "AliasedPointerEXT\0" // IR(20603, 18)
  "MemberOffsetNV\0" // IR(20621, 15)
  "HitObjectShaderRecordBufferNV\0" // IR(20636, 30)
  "HitObjectShaderRecordBufferEXT\0" // IR(20666, 31)
  "BankNV\0" // IR(20697, 7)
  "BindlessSamplerNV\0" // IR(20704, 18)
  "BindlessImageNV\0" // IR(20722, 16)
  "BoundSamplerNV\0" // IR(20738, 15)
  "BoundImageNV\0" // IR(20753, 13)
  "CooperativeMatrixTransposeEXT\0" // IR(20766, 30)
  "SIMTCallINTEL\0" // IR(20796, 14)
  "ReferencedIndirectlyINTEL\0" // IR(20810, 26)
  "ClobberINTEL\0" // IR(20836, 13)
  "SideEffectsINTEL\0" // IR(20849, 17)
  "VectorComputeVariableINTEL\0" // IR(20866, 27)
  "FuncParamIOKindINTEL\0" // IR(20893, 21)
  "VectorComputeFunctionINTEL\0" // IR(20914, 27)
  "StackCallINTEL\0" // IR(20941, 15)
  "GlobalVariableOffsetINTEL\0" // IR(20956, 26)
  "CounterBuffer\0" // IR(20982, 14)
  "HlslCounterBufferGOOGLE\0" // IR(20996, 24)
  "UserSemantic\0" // IR(21020, 13)
  "HlslSemanticGOOGLE\0" // IR(21033, 19)
  "UserTypeGOOGLE\0" // IR(21052, 15)
  "FunctionRoundingModeINTEL\0" // IR(21067, 26)
  "SPV_OPERAND_TYPE_FPDENORM_MODE\0" // IR(21093, 31)
  "FunctionDenormModeINTEL\0" // IR(21124, 24)
  "RegisterALTERA\0" // IR(21148, 15)
  "RegisterINTEL\0" // IR(21163, 14)
  "MemoryALTERA\0" // IR(21177, 13)
  "MemoryINTEL\0" // IR(21190, 12)
  "NumbanksALTERA\0" // IR(21202, 15)
  "NumbanksINTEL\0" // IR(21217, 14)
  "BankwidthALTERA\0" // IR(21231, 16)
  "BankwidthINTEL\0" // IR(21247, 15)
  "MaxPrivateCopiesALTERA\0" // IR(21262, 23)
  "MaxPrivateCopiesINTEL\0" // IR(21285, 22)
  "SinglepumpALTERA\0" // IR(21307, 17)
  "SinglepumpINTEL\0" // IR(21324, 16)
  "DoublepumpALTERA\0" // IR(21340, 17)
  "DoublepumpINTEL\0" // IR(21357, 16)
  "MaxReplicatesALTERA\0" // IR(21373, 20)
  "MaxReplicatesINTEL\0" // IR(21393, 19)
  "SimpleDualPortALTERA\0" // IR(21412, 21)
  "SimpleDualPortINTEL\0" // IR(21433, 20)
  "MergeALTERA\0" // IR(21453, 12)
  "MergeINTEL\0" // IR(21465, 11)
  "SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER\0" // IR(21476, 42)
  "BankBitsALTERA\0" // IR(21518, 15)
  "BankBitsINTEL\0" // IR(21533, 14)
  "ForcePow2DepthALTERA\0" // IR(21547, 21)
  "ForcePow2DepthINTEL\0" // IR(21568, 20)
  "StridesizeALTERA\0" // IR(21588, 17)
  "StridesizeINTEL\0" // IR(21605, 16)
  "WordsizeALTERA\0" // IR(21621, 15)
  "WordsizeINTEL\0" // IR(21636, 14)
  "TrueDualPortALTERA\0" // IR(21650, 19)
  "TrueDualPortINTEL\0" // IR(21669, 18)
  "BurstCoalesceALTERA\0" // IR(21687, 20)
  "BurstCoalesceINTEL\0" // IR(21707, 19)
  "CacheSizeALTERA\0" // IR(21726, 16)
  "CacheSizeINTEL\0" // IR(21742, 15)
  "DontStaticallyCoalesceALTERA\0" // IR(21757, 29)
  "DontStaticallyCoalesceINTEL\0" // IR(21786, 28)
  "PrefetchALTERA\0" // IR(21814, 15)
  "PrefetchINTEL\0" // IR(21829, 14)
  "StallEnableALTERA\0" // IR(21843, 18)
  "StallEnableINTEL\0" // IR(21861, 17)
  "FuseLoopsInFunctionALTERA\0" // IR(21878, 26)
  "FuseLoopsInFunctionINTEL\0" // IR(21904, 25)
  "MathOpDSPModeALTERA\0" // IR(21929, 20)
  "MathOpDSPModeINTEL\0" // IR(21949, 19)
  "AliasScopeINTEL\0" // IR(21968, 16)
  "NoAliasINTEL\0" // IR(21984, 13)
  "InitiationIntervalALTERA\0" // IR(21997, 25)
  "InitiationIntervalINTEL\0" // IR(22022, 24)
  "MaxConcurrencyALTERA\0" // IR(22046, 21)
  "MaxConcurrencyINTEL\0" // IR(22067, 20)
  "PipelineEnableALTERA\0" // IR(22087, 21)
  "PipelineEnableINTEL\0" // IR(22108, 20)
  "BufferLocationALTERA\0" // IR(22128, 21)
  "BufferLocationINTEL\0" // IR(22149, 20)
  "IOPipeStorageALTERA\0" // IR(22169, 20)
  "IOPipeStorageINTEL\0" // IR(22189, 19)
  "SPV_OPERAND_TYPE_FPOPERATION_MODE\0" // IR(22208, 34)
  "FunctionFloatingPointModeINTEL\0" // IR(22242, 31)
  "SingleElementVectorINTEL\0" // IR(22273, 25)
  "VectorComputeCallableFunctionINTEL\0" // IR(22298, 35)
  "MediaBlockIOINTEL\0" // IR(22333, 18)
  "StallFreeALTERA\0" // IR(22351, 16)
  "StallFreeINTEL\0" // IR(22367, 15)
  "SPV_OPERAND_TYPE_LITERAL_FLOAT\0" // IR(22382, 31)
  "FPMaxErrorDecorationINTEL\0" // IR(22413, 26)
  "LatencyControlLabelALTERA\0" // IR(22439, 26)
  "LatencyControlLabelINTEL\0" // IR(22465, 25)
  "LatencyControlConstraintALTERA\0" // IR(22490, 31)
  "LatencyControlConstraintINTEL\0" // IR(22521, 30)
  "ConduitKernelArgumentALTERA\0" // IR(22551, 28)
  "ConduitKernelArgumentINTEL\0" // IR(22579, 27)
  "RegisterMapKernelArgumentALTERA\0" // IR(22606, 32)
  "RegisterMapKernelArgumentINTEL\0" // IR(22638, 31)
  "MMHostInterfaceAddressWidthALTERA\0" // IR(22669, 34)
  "MMHostInterfaceAddressWidthINTEL\0" // IR(22703, 33)
  "MMHostInterfaceDataWidthALTERA\0" // IR(22736, 31)
  "MMHostInterfaceDataWidthINTEL\0" // IR(22767, 30)
  "MMHostInterfaceLatencyALTERA\0" // IR(22797, 29)
  "MMHostInterfaceLatencyINTEL\0" // IR(22826, 28)
  "SPV_OPERAND_TYPE_ACCESS_QUALIFIER\0" // IR(22854, 34)
  "MMHostInterfaceReadWriteModeALTERA\0" // IR(22888, 35)
  "MMHostInterfaceReadWriteModeINTEL\0" // IR(22923, 34)
  "MMHostInterfaceMaxBurstALTERA\0" // IR(22957, 30)
  "MMHostInterfaceMaxBurstINTEL\0" // IR(22987, 29)
  "MMHostInterfaceWaitRequestALTERA\0" // IR(23016, 33)
  "MMHostInterfaceWaitRequestINTEL\0" // IR(23049, 32)
  "StableKernelArgumentALTERA\0" // IR(23081, 27)
  "StableKernelArgumentINTEL\0" // IR(23108, 26)
  "SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER\0" // IR(23134, 39)
  "HostAccessINTEL\0" // IR(23173, 16)
  "SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER\0" // IR(23189, 47)
  "InitModeALTERA\0" // IR(23236, 15)
  "InitModeINTEL\0" // IR(23251, 14)
  "ImplementInRegisterMapALTERA\0" // IR(23265, 29)
  "ImplementInRegisterMapINTEL\0" // IR(23294, 28)
  "ConditionalINTEL\0" // IR(23322, 17)
  "SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL\0" // IR(23339, 36)
  "CacheControlLoadINTEL\0" // IR(23375, 22)
  "SPV_OPERAND_TYPE_STORE_CACHE_CONTROL\0" // IR(23397, 37)
  "CacheControlStoreINTEL\0" // IR(23434, 23)
  "1D\0" // IR(23457, 3)
  "2D\0" // IR(23460, 3)
  "3D\0" // IR(23463, 3)
  "Cube\0" // IR(23466, 5)
  "Rect\0" // IR(23471, 5)
  "Buffer\0" // IR(23476, 7)
  "SubpassData\0" // IR(23483, 12)
  "TileImageDataEXT\0" // IR(23495, 17)
  "Invocations\0" // IR(23512, 12)
  "SpacingEqual\0" // IR(23524, 13)
  "SpacingFractionalEven\0" // IR(23537, 22)
  "SpacingFractionalOdd\0" // IR(23559, 21)
  "VertexOrderCw\0" // IR(23580, 14)
  "VertexOrderCcw\0" // IR(23594, 15)
  "PixelCenterInteger\0" // IR(23609, 19)
  "OriginUpperLeft\0" // IR(23628, 16)
  "OriginLowerLeft\0" // IR(23644, 16)
  "EarlyFragmentTests\0" // IR(23660, 19)
  "PointMode\0" // IR(23679, 10)
  "Xfb\0" // IR(23689, 4)
  "DepthReplacing\0" // IR(23693, 15)
  "DepthGreater\0" // IR(23708, 13)
  "DepthLess\0" // IR(23721, 10)
  "DepthUnchanged\0" // IR(23731, 15)
  "LocalSize\0" // IR(23746, 10)
  "LocalSizeHint\0" // IR(23756, 14)
  "InputPoints\0" // IR(23770, 12)
  "InputLines\0" // IR(23782, 11)
  "InputLinesAdjacency\0" // IR(23793, 20)
  "Triangles\0" // IR(23813, 10)
  "InputTrianglesAdjacency\0" // IR(23823, 24)
  "Quads\0" // IR(23847, 6)
  "Isolines\0" // IR(23853, 9)
  "OutputVertices\0" // IR(23862, 15)
  "OutputPoints\0" // IR(23877, 13)
  "OutputLineStrip\0" // IR(23890, 16)
  "OutputTriangleStrip\0" // IR(23906, 20)
  "VecTypeHint\0" // IR(23926, 12)
  "ContractionOff\0" // IR(23938, 15)
  "Initializer\0" // IR(23953, 12)
  "Finalizer\0" // IR(23965, 10)
  "SubgroupsPerWorkgroup\0" // IR(23975, 22)
  "SubgroupsPerWorkgroupId\0" // IR(23997, 24)
  "LocalSizeId\0" // IR(24021, 12)
  "LocalSizeHintId\0" // IR(24033, 16)
  "NonCoherentColorAttachmentReadEXT\0" // IR(24049, 34)
  "NonCoherentDepthAttachmentReadEXT\0" // IR(24083, 34)
  "NonCoherentStencilAttachmentReadEXT\0" // IR(24117, 36)
  "SubgroupUniformControlFlowKHR\0" // IR(24153, 30)
  "PostDepthCoverage\0" // IR(24183, 18)
  "NonCoherentTileAttachmentReadQCOM\0" // IR(24201, 34)
  "TileShadingRateQCOM\0" // IR(24235, 20)
  "SubgroupSizeHalfQCOM\0" // IR(24255, 21)
  "SubgroupSizeFullQCOM\0" // IR(24276, 21)
  "EarlyAndLateFragmentTestsAMD\0" // IR(24297, 29)
  "StencilRefReplacingEXT\0" // IR(24326, 23)
  "CoalescingAMDX\0" // IR(24349, 15)
  "IsApiEntryAMDX\0" // IR(24364, 15)
  "MaxNodeRecursionAMDX\0" // IR(24379, 21)
  "StaticNumWorkgroupsAMDX\0" // IR(24400, 24)
  "MaxNumWorkgroupsAMDX\0" // IR(24424, 21)
  "StencilRefUnchangedFrontAMD\0" // IR(24445, 28)
  "StencilRefGreaterFrontAMD\0" // IR(24473, 26)
  "StencilRefLessFrontAMD\0" // IR(24499, 23)
  "StencilRefUnchangedBackAMD\0" // IR(24522, 27)
  "StencilRefGreaterBackAMD\0" // IR(24549, 25)
  "StencilRefLessBackAMD\0" // IR(24574, 22)
  "QuadDerivativesKHR\0" // IR(24596, 19)
  "RequireFullQuadsKHR\0" // IR(24615, 20)
  "SharesInputWithAMDX\0" // IR(24635, 20)
  "ArithmeticPoisonKHR\0" // IR(24655, 20)
  "OutputLinesEXT\0" // IR(24675, 15)
  "OutputLinesNV\0" // IR(24690, 14)
  "OutputPrimitivesEXT\0" // IR(24704, 20)
  "OutputPrimitivesNV\0" // IR(24724, 19)
  "DerivativeGroupQuadsKHR\0" // IR(24743, 24)
  "DerivativeGroupQuadsNV\0" // IR(24767, 23)
  "DerivativeGroupLinearKHR\0" // IR(24790, 25)
  "DerivativeGroupLinearNV\0" // IR(24815, 24)
  "OutputTrianglesEXT\0" // IR(24839, 19)
  "OutputTrianglesNV\0" // IR(24858, 18)
  "PixelInterlockOrderedEXT\0" // IR(24876, 25)
  "PixelInterlockUnorderedEXT\0" // IR(24901, 27)
  "SampleInterlockOrderedEXT\0" // IR(24928, 26)
  "SampleInterlockUnorderedEXT\0" // IR(24954, 28)
  "ShadingRateInterlockOrderedEXT\0" // IR(24982, 31)
  "ShadingRateInterlockUnorderedEXT\0" // IR(25013, 33)
  "SharedLocalMemorySizeINTEL\0" // IR(25046, 27)
  "RoundingModeRTPINTEL\0" // IR(25073, 21)
  "RoundingModeRTNINTEL\0" // IR(25094, 21)
  "FloatingPointModeALTINTEL\0" // IR(25115, 26)
  "FloatingPointModeIEEEINTEL\0" // IR(25141, 27)
  "MaxWorkgroupSizeINTEL\0" // IR(25168, 22)
  "MaxWorkDimINTEL\0" // IR(25190, 16)
  "NoGlobalOffsetINTEL\0" // IR(25206, 20)
  "NumSIMDWorkitemsINTEL\0" // IR(25226, 22)
  "SchedulerTargetFmaxMhzINTEL\0" // IR(25248, 28)
  "MaximallyReconvergesKHR\0" // IR(25276, 24)
  "FPFastMathDefault\0" // IR(25300, 18)
  "OpacityMicromapIdKHR\0" // IR(25318, 21)
  "StreamingInterfaceINTEL\0" // IR(25339, 24)
  "RegisterMapInterfaceINTEL\0" // IR(25363, 26)
  "NamedBarrierCountINTEL\0" // IR(25389, 23)
  "MaximumRegistersINTEL\0" // IR(25412, 22)
  "MaximumRegistersIdINTEL\0" // IR(25434, 24)
  "SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS\0" // IR(25458, 51)
  "NamedMaximumRegistersINTEL\0" // IR(25509, 27)
  "Vertex\0" // IR(25536, 7)
  "TessellationControl\0" // IR(25543, 20)
  "TessellationEvaluation\0" // IR(25563, 23)
  "GLCompute\0" // IR(25586, 10)
  "TaskNV\0" // IR(25596, 7)
  "MeshNV\0" // IR(25603, 7)
  "RayGenerationKHR\0" // IR(25610, 17)
  "RayGenerationNV\0" // IR(25627, 16)
  "IntersectionKHR\0" // IR(25643, 16)
  "IntersectionNV\0" // IR(25659, 15)
  "AnyHitKHR\0" // IR(25674, 10)
  "AnyHitNV\0" // IR(25684, 9)
  "ClosestHitKHR\0" // IR(25693, 14)
  "ClosestHitNV\0" // IR(25707, 13)
  "MissKHR\0" // IR(25720, 8)
  "MissNV\0" // IR(25728, 7)
  "CallableKHR\0" // IR(25735, 12)
  "CallableNV\0" // IR(25747, 11)
  "TaskEXT\0" // IR(25758, 8)
  "MeshEXT\0" // IR(25766, 8)
  "Preserve\0" // IR(25774, 9)
  "FlushToZero\0" // IR(25783, 12)
  "BFloat16KHR\0" // IR(25795, 12)
  "Float8E4M3EXT\0" // IR(25807, 14)
  "Float8E5M2EXT\0" // IR(25821, 14)
  "Float6E2M3EXT\0" // IR(25835, 14)
  "Float6E3M2EXT\0" // IR(25849, 14)
  "Float4E2M1EXT\0" // IR(25863, 14)
  "IEEE\0" // IR(25877, 5)
  "ALT\0" // IR(25882, 4)
  "NotNaN\0" // IR(25886, 7)
  "NotInf\0" // IR(25893, 7)
  "NSZ\0" // IR(25900, 4)
  "AllowRecip\0" // IR(25904, 11)
  "Fast\0" // IR(25915, 5)
  "AllowContract\0" // IR(25920, 14)
  "AllowContractFastINTEL\0" // IR(25934, 23)
  "AllowReassoc\0" // IR(25957, 13)
  "AllowReassocINTEL\0" // IR(25970, 18)
  "AllowTransform\0" // IR(25988, 15)
  "RTE\0" // IR(26003, 4)
  "RTZ\0" // IR(26007, 4)
  "RTP\0" // IR(26011, 4)
  "RTN\0" // IR(26015, 4)
  "Vertical2Pixels\0" // IR(26019, 16)
  "Vertical4Pixels\0" // IR(26035, 16)
  "Horizontal2Pixels\0" // IR(26051, 18)
  "Horizontal4Pixels\0" // IR(26069, 18)
  "Inline\0" // IR(26087, 7)
  "DontInline\0" // IR(26094, 11)
  "Pure\0" // IR(26105, 5)
  "Const\0" // IR(26110, 6)
  "Zext\0" // IR(26116, 5)
  "Sext\0" // IR(26121, 5)
  "ByVal\0" // IR(26126, 6)
  "Sret\0" // IR(26132, 5)
  "NoAlias\0" // IR(26137, 8)
  "NoCapture\0" // IR(26145, 10)
  "NoWrite\0" // IR(26155, 8)
  "NoReadWrite\0" // IR(26163, 12)
  "RuntimeAlignedALTERA\0" // IR(26175, 21)
  "RuntimeAlignedINTEL\0" // IR(26196, 20)
  "Gather4x1QCOM\0" // IR(26216, 14)
  "GatherDQCOM\0" // IR(26230, 12)
  "GatherH2QCOM\0" // IR(26242, 13)
  "GatherV2QCOM\0" // IR(26255, 13)
  "Reduce\0" // IR(26268, 7)
  "InclusiveScan\0" // IR(26275, 14)
  "ExclusiveScan\0" // IR(26289, 14)
  "ClusteredReduce\0" // IR(26303, 16)
  "PartitionedReduceEXT\0" // IR(26319, 21)
  "PartitionedReduceNV\0" // IR(26340, 20)
  "PartitionedInclusiveScanEXT\0" // IR(26360, 28)
  "PartitionedInclusiveScanNV\0" // IR(26388, 27)
  "PartitionedExclusiveScanEXT\0" // IR(26415, 28)
  "PartitionedExclusiveScanNV\0" // IR(26443, 27)
  "NoneINTEL\0" // IR(26470, 10)
  "ReadINTEL\0" // IR(26480, 10)
  "WriteINTEL\0" // IR(26490, 11)
  "ReadWriteINTEL\0" // IR(26501, 15)
  "Bias\0" // IR(26516, 5)
  "Lod\0" // IR(26521, 4)
  "Grad\0" // IR(26525, 5)
  "ConstOffset\0" // IR(26530, 12)
  "ConstOffsets\0" // IR(26542, 13)
  "MakeTexelAvailable\0" // IR(26555, 19)
  "MakeTexelAvailableKHR\0" // IR(26574, 22)
  "MakeTexelVisible\0" // IR(26596, 17)
  "MakeTexelVisibleKHR\0" // IR(26613, 20)
  "NonPrivateTexel\0" // IR(26633, 16)
  "NonPrivateTexelKHR\0" // IR(26649, 19)
  "VolatileTexel\0" // IR(26668, 14)
  "VolatileTexelKHR\0" // IR(26682, 17)
  "SignExtend\0" // IR(26699, 11)
  "ZeroExtend\0" // IR(26710, 11)
  "Nontemporal\0" // IR(26721, 12)
  "Offsets\0" // IR(26733, 8)
  "SnormInt8\0" // IR(26741, 10)
  "SnormInt16\0" // IR(26751, 11)
  "UnormInt8\0" // IR(26762, 10)
  "UnormInt16\0" // IR(26772, 11)
  "UnormShort565\0" // IR(26783, 14)
  "UnormShort555\0" // IR(26797, 14)
  "UnormInt101010\0" // IR(26811, 15)
  "SignedInt8\0" // IR(26826, 11)
  "SignedInt16\0" // IR(26837, 12)
  "SignedInt32\0" // IR(26849, 12)
  "UnsignedInt8\0" // IR(26861, 13)
  "UnsignedInt16\0" // IR(26874, 14)
  "UnsignedInt32\0" // IR(26888, 14)
  "HalfFloat\0" // IR(26902, 10)
  "UnormInt24\0" // IR(26912, 11)
  "UnormInt101010_2\0" // IR(26923, 17)
  "UnormInt10X6EXT\0" // IR(26940, 16)
  "UnsignedIntRaw10EXT\0" // IR(26956, 20)
  "UnsignedIntRaw12EXT\0" // IR(26976, 20)
  "UnormInt2_101010EXT\0" // IR(26996, 20)
  "UnsignedInt10X6EXT\0" // IR(27016, 19)
  "UnsignedInt12X4EXT\0" // IR(27035, 19)
  "UnsignedInt14X2EXT\0" // IR(27054, 19)
  "UnormInt12X4EXT\0" // IR(27073, 16)
  "UnormInt14X2EXT\0" // IR(27089, 16)
  "R\0" // IR(27105, 2)
  "A\0" // IR(27107, 2)
  "RG\0" // IR(27109, 3)
  "RA\0" // IR(27112, 3)
  "RGB\0" // IR(27115, 4)
  "RGBA\0" // IR(27119, 5)
  "BGRA\0" // IR(27124, 5)
  "ARGB\0" // IR(27129, 5)
  "Intensity\0" // IR(27134, 10)
  "Luminance\0" // IR(27144, 10)
  "Rx\0" // IR(27154, 3)
  "RGx\0" // IR(27157, 4)
  "RGBx\0" // IR(27161, 5)
  "Depth\0" // IR(27166, 6)
  "DepthStencil\0" // IR(27172, 13)
  "sRGB\0" // IR(27185, 5)
  "sRGBx\0" // IR(27190, 6)
  "sRGBA\0" // IR(27196, 6)
  "sBGRA\0" // IR(27202, 6)
  "ABGR\0" // IR(27208, 5)
  "InitOnDeviceReprogramALTERA\0" // IR(27213, 28)
  "InitOnDeviceReprogramINTEL\0" // IR(27241, 27)
  "InitOnDeviceResetALTERA\0" // IR(27268, 24)
  "InitOnDeviceResetINTEL\0" // IR(27292, 23)
  "NoWait\0" // IR(27315, 7)
  "WaitKernel\0" // IR(27322, 11)
  "WaitWorkGroup\0" // IR(27333, 14)
  "CmdExecTime\0" // IR(27347, 12)
  "MayUsePrintf\0" // IR(27359, 13)
  "Export\0" // IR(27372, 7)
  "Import\0" // IR(27379, 7)
  "LinkOnceODR\0" // IR(27386, 12)
  "WeakAMD\0" // IR(27398, 8)
  "UncachedINTEL\0" // IR(27406, 14)
  "CachedINTEL\0" // IR(27420, 12)
  "StreamingINTEL\0" // IR(27432, 15)
  "InvalidateAfterReadINTEL\0" // IR(27447, 25)
  "ConstCachedINTEL\0" // IR(27472, 17)
  "Unroll\0" // IR(27489, 7)
  "DontUnroll\0" // IR(27496, 11)
  "DependencyInfinite\0" // IR(27507, 19)
  "DependencyLength\0" // IR(27526, 17)
  "MinIterations\0" // IR(27543, 14)
  "MaxIterations\0" // IR(27557, 14)
  "IterationMultiple\0" // IR(27571, 18)
  "PeelCount\0" // IR(27589, 10)
  "PartialCount\0" // IR(27599, 13)
  "DependencyArrayALTERA\0" // IR(27612, 22)
  "DependencyArrayINTEL\0" // IR(27634, 21)
  "LoopCoalesceALTERA\0" // IR(27655, 19)
  "LoopCoalesceINTEL\0" // IR(27674, 18)
  "MaxInterleavingALTERA\0" // IR(27692, 22)
  "MaxInterleavingINTEL\0" // IR(27714, 21)
  "SpeculatedIterationsALTERA\0" // IR(27735, 27)
  "SpeculatedIterationsINTEL\0" // IR(27762, 26)
  "NoFusionALTERA\0" // IR(27788, 15)
  "NoFusionINTEL\0" // IR(27803, 14)
  "LoopCountALTERA\0" // IR(27817, 16)
  "LoopCountINTEL\0" // IR(27833, 15)
  "MaxReinvocationDelayALTERA\0" // IR(27848, 27)
  "MaxReinvocationDelayINTEL\0" // IR(27875, 26)
  "MatrixASignedComponentsINTEL\0" // IR(27901, 29)
  "MatrixBSignedComponentsINTEL\0" // IR(27930, 29)
  "MatrixCBFloat16INTEL\0" // IR(27959, 21)
  "MatrixResultBFloat16INTEL\0" // IR(27980, 26)
  "MatrixAPackedInt8INTEL\0" // IR(28006, 23)
  "MatrixBPackedInt8INTEL\0" // IR(28029, 23)
  "MatrixAPackedInt4INTEL\0" // IR(28052, 23)
  "MatrixBPackedInt4INTEL\0" // IR(28075, 23)
  "MatrixATF32INTEL\0" // IR(28098, 17)
  "MatrixBTF32INTEL\0" // IR(28115, 17)
  "MatrixAPackedFloat16INTEL\0" // IR(28132, 26)
  "MatrixBPackedFloat16INTEL\0" // IR(28158, 26)
  "MatrixAPackedBFloat16INTEL\0" // IR(28184, 27)
  "MatrixBPackedBFloat16INTEL\0" // IR(28211, 27)
  "MatrixAPackedFloat8E4M3INTEL\0" // IR(28238, 29)
  "MatrixBPackedFloat8E4M3INTEL\0" // IR(28267, 29)
  "MatrixAPackedFloat8E5M2INTEL\0" // IR(28296, 29)
  "MatrixBPackedFloat8E5M2INTEL\0" // IR(28325, 29)
  "MatrixAPackedFloat4E2M1INTEL\0" // IR(28354, 29)
  "MatrixBPackedFloat4E2M1INTEL\0" // IR(28383, 29)
  "Aligned\0" // IR(28412, 8)
  "MakePointerAvailable\0" // IR(28420, 21)
  "MakePointerAvailableKHR\0" // IR(28441, 24)
  "MakePointerVisible\0" // IR(28465, 19)
  "MakePointerVisibleKHR\0" // IR(28484, 22)
  "NonPrivatePointer\0" // IR(28506, 18)
  "NonPrivatePointerKHR\0" // IR(28524, 21)
  "AliasScopeINTELMask\0" // IR(28545, 20)
  "NoAliasINTELMask\0" // IR(28565, 17)
  "Simple\0" // IR(28582, 7)
  "GLSL450\0" // IR(28589, 8)
  "OpenCL\0" // IR(28597, 7)
  "Vulkan\0" // IR(28604, 7)
  "VulkanKHR\0" // IR(28611, 10)
  "Relaxed\0" // IR(28621, 8)
  "Acquire\0" // IR(28629, 8)
  "Release\0" // IR(28637, 8)
  "AcquireRelease\0" // IR(28645, 15)
  "SequentiallyConsistent\0" // IR(28660, 23)
  "UniformMemory\0" // IR(28683, 14)
  "SubgroupMemory\0" // IR(28697, 15)
  "WorkgroupMemory\0" // IR(28712, 16)
  "CrossWorkgroupMemory\0" // IR(28728, 21)
  "AtomicCounterMemory\0" // IR(28749, 20)
  "ImageMemory\0" // IR(28769, 12)
  "OutputMemory\0" // IR(28781, 13)
  "OutputMemoryKHR\0" // IR(28794, 16)
  "MakeAvailable\0" // IR(28810, 14)
  "MakeAvailableKHR\0" // IR(28824, 17)
  "MakeVisible\0" // IR(28841, 12)
  "MakeVisibleKHR\0" // IR(28853, 15)
  "AutoINTEL\0" // IR(28868, 10)
  "WRAP\0" // IR(28878, 5)
  "SAT\0" // IR(28883, 4)
  "SAT_ZERO\0" // IR(28887, 9)
  "SAT_SYM\0" // IR(28896, 8)
  "PackedVectorFormat4x8Bit\0" // IR(28904, 25)
  "PackedVectorFormat4x8BitKHR\0" // IR(28929, 28)
  "TRN\0" // IR(28957, 4)
  "TRN_ZERO\0" // IR(28961, 9)
  "RND\0" // IR(28970, 4)
  "RND_ZERO\0" // IR(28974, 9)
  "RND_INF\0" // IR(28983, 8)
  "RND_MIN_INF\0" // IR(28991, 12)
  "RND_CONV\0" // IR(29003, 9)
  "RND_CONV_ODD\0" // IR(29012, 13)
  "RobustnessPerComponentNV\0" // IR(29025, 25)
  "RobustnessPerElementNV\0" // IR(29050, 23)
  "OpaqueKHR\0" // IR(29073, 10)
  "NoOpaqueKHR\0" // IR(29083, 12)
  "TerminateOnFirstHitKHR\0" // IR(29095, 23)
  "SkipClosestHitShaderKHR\0" // IR(29118, 24)
  "CullBackFacingTrianglesKHR\0" // IR(29142, 27)
  "CullFrontFacingTrianglesKHR\0" // IR(29169, 28)
  "CullOpaqueKHR\0" // IR(29197, 14)
  "CullNoOpaqueKHR\0" // IR(29211, 16)
  "SkipTrianglesKHR\0" // IR(29227, 17)
  "SkipBuiltinPrimitivesNV\0" // IR(29244, 24)
  "SkipAABBsKHR\0" // IR(29268, 13)
  "ForceOpacityMicromap2StateKHR\0" // IR(29281, 30)
  "ForceOpacityMicromap2StateEXT\0" // IR(29311, 30)
  "RayQueryCandidateIntersectionTriangleKHR\0" // IR(29341, 41)
  "RayQueryCandidateIntersectionAABBKHR\0" // IR(29382, 37)
  "RayQueryCommittedIntersectionNoneKHR\0" // IR(29419, 37)
  "RayQueryCommittedIntersectionTriangleKHR\0" // IR(29456, 41)
  "RayQueryCommittedIntersectionGeneratedKHR\0" // IR(29497, 42)
  "RayQueryCandidateIntersectionKHR\0" // IR(29539, 33)
  "RayQueryCommittedIntersectionKHR\0" // IR(29572, 33)
  "ClampToEdge\0" // IR(29605, 12)
  "Clamp\0" // IR(29617, 6)
  "Repeat\0" // IR(29623, 7)
  "RepeatMirrored\0" // IR(29630, 15)
  "Nearest\0" // IR(29645, 8)
  "Linear\0" // IR(29653, 7)
  "Unknown\0" // IR(29660, 8)
  "Rgba32f\0" // IR(29668, 8)
  "Rgba16f\0" // IR(29676, 8)
  "R32f\0" // IR(29684, 5)
  "Rgba8\0" // IR(29689, 6)
  "Rgba8Snorm\0" // IR(29695, 11)
  "Rg32f\0" // IR(29706, 6)
  "Rg16f\0" // IR(29712, 6)
  "R11fG11fB10f\0" // IR(29718, 13)
  "R16f\0" // IR(29731, 5)
  "Rgba16\0" // IR(29736, 7)
  "Rgb10A2\0" // IR(29743, 8)
  "Rg16\0" // IR(29751, 5)
  "Rg8\0" // IR(29756, 4)
  "R16\0" // IR(29760, 4)
  "R8\0" // IR(29764, 3)
  "Rgba16Snorm\0" // IR(29767, 12)
  "Rg16Snorm\0" // IR(29779, 10)
  "Rg8Snorm\0" // IR(29789, 9)
  "R16Snorm\0" // IR(29798, 9)
  "R8Snorm\0" // IR(29807, 8)
  "Rgba32i\0" // IR(29815, 8)
  "Rgba16i\0" // IR(29823, 8)
  "Rgba8i\0" // IR(29831, 7)
  "R32i\0" // IR(29838, 5)
  "Rg32i\0" // IR(29843, 6)
  "Rg16i\0" // IR(29849, 6)
  "Rg8i\0" // IR(29855, 5)
  "R16i\0" // IR(29860, 5)
  "R8i\0" // IR(29865, 4)
  "Rgba32ui\0" // IR(29869, 9)
  "Rgba16ui\0" // IR(29878, 9)
  "Rgba8ui\0" // IR(29887, 8)
  "R32ui\0" // IR(29895, 6)
  "Rgb10a2ui\0" // IR(29901, 10)
  "Rg32ui\0" // IR(29911, 7)
  "Rg16ui\0" // IR(29918, 7)
  "Rg8ui\0" // IR(29925, 6)
  "R16ui\0" // IR(29931, 6)
  "R8ui\0" // IR(29937, 5)
  "R64ui\0" // IR(29942, 6)
  "R64i\0" // IR(29948, 5)
  "NV12QCOM\0" // IR(29953, 9)
  "NV12YQCOM\0" // IR(29962, 10)
  "NV12UVQCOM\0" // IR(29972, 11)
  "P010QCOM\0" // IR(29983, 9)
  "P010YQCOM\0" // IR(29992, 10)
  "P010UVQCOM\0" // IR(30002, 11)
  "TP10QCOM\0" // IR(30013, 9)
  "TP10YQCOM\0" // IR(30022, 10)
  "TP10UVQCOM\0" // IR(30032, 11)
  "UNORM_MIPI10QCOM\0" // IR(30043, 17)
  "UNORM_MIPI12QCOM\0" // IR(30060, 17)
  "UNSIGNED_MIPI10QCOM\0" // IR(30077, 20)
  "UNSIGNED_MIPI12QCOM\0" // IR(30097, 20)
  "CompressedRGBAQCOM\0" // IR(30117, 19)
  "CompressedRGBxQCOM\0" // IR(30136, 19)
  "CompressedNV12QCOM\0" // IR(30155, 19)
  "CompressedNV12YQCOM\0" // IR(30174, 20)
  "CompressedNV12UVQCOM\0" // IR(30194, 21)
  "CompressedP010QCOM\0" // IR(30215, 19)
  "CompressedP010YQCOM\0" // IR(30234, 20)
  "CompressedP010UVQCOM\0" // IR(30254, 21)
  "CompressedTP10QCOM\0" // IR(30275, 19)
  "CompressedTP10YQCOM\0" // IR(30294, 20)
  "CompressedTP10UVQCOM\0" // IR(30314, 21)
  "CompressedNV124RQCOM\0" // IR(30335, 21)
  "CompressedNV124RYQCOM\0" // IR(30356, 22)
  "CompressedNV124RUVQCOM\0" // IR(30378, 23)
  "CrossDevice\0" // IR(30401, 12)
  "Device\0" // IR(30413, 7)
  "Workgroup\0" // IR(30420, 10)
  "Subgroup\0" // IR(30430, 9)
  "Invocation\0" // IR(30439, 11)
  "QueueFamily\0" // IR(30450, 12)
  "QueueFamilyKHR\0" // IR(30462, 15)
  "ShaderCallKHR\0" // IR(30477, 14)
  "Flatten\0" // IR(30491, 8)
  "DontFlatten\0" // IR(30499, 12)
  "IdentifierPossibleDuplicates\0" // IR(30511, 29)
  "FlagUnknownPhysicalLayout\0" // IR(30540, 26)
  "ESSL\0" // IR(30566, 5)
  "GLSL\0" // IR(30571, 5)
  "OpenCL_C\0" // IR(30576, 9)
  "OpenCL_CPP\0" // IR(30585, 11)
  "HLSL\0" // IR(30596, 5)
  "CPP_for_OpenCL\0" // IR(30601, 15)
  "SYCL\0" // IR(30616, 5)
  "HERO_C\0" // IR(30621, 7)
  "NZSL\0" // IR(30628, 5)
  "WGSL\0" // IR(30633, 5)
  "Slang\0" // IR(30638, 6)
  "Zig\0" // IR(30644, 4)
  "Rust\0" // IR(30648, 5)
  "Pred\0" // IR(30653, 5)
  "ApilaJai\0" // IR(30658, 9)
  "UniformConstant\0" // IR(30667, 16)
  "Input\0" // IR(30683, 6)
  "Output\0" // IR(30689, 7)
  "CrossWorkgroup\0" // IR(30696, 15)
  "Private\0" // IR(30711, 8)
  "Function\0" // IR(30719, 9)
  "Generic\0" // IR(30728, 8)
  "PushConstant\0" // IR(30736, 13)
  "AtomicCounter\0" // IR(30749, 14)
  "Image\0" // IR(30763, 6)
  "StorageBuffer\0" // IR(30769, 14)
  "TileImageEXT\0" // IR(30783, 13)
  "TileAttachmentQCOM\0" // IR(30796, 19)
  "NodePayloadAMDX\0" // IR(30815, 16)
  "CallableDataKHR\0" // IR(30831, 16)
  "CallableDataNV\0" // IR(30847, 15)
  "IncomingCallableDataKHR\0" // IR(30862, 24)
  "IncomingCallableDataNV\0" // IR(30886, 23)
  "RayPayloadKHR\0" // IR(30909, 14)
  "RayPayloadNV\0" // IR(30923, 13)
  "HitAttributeKHR\0" // IR(30936, 16)
  "HitAttributeNV\0" // IR(30952, 15)
  "IncomingRayPayloadKHR\0" // IR(30967, 22)
  "IncomingRayPayloadNV\0" // IR(30989, 21)
  "ShaderRecordBufferKHR\0" // IR(31010, 22)
  "ShaderRecordBufferNV\0" // IR(31032, 21)
  "PhysicalStorageBuffer\0" // IR(31053, 22)
  "PhysicalStorageBufferEXT\0" // IR(31075, 25)
  "HitObjectAttributeNV\0" // IR(31100, 21)
  "TaskPayloadWorkgroupEXT\0" // IR(31121, 24)
  "HitObjectAttributeEXT\0" // IR(31145, 22)
  "CodeSectionINTEL\0" // IR(31167, 17)
  "DeviceOnlyALTERA\0" // IR(31184, 17)
  "DeviceOnlyINTEL\0" // IR(31201, 16)
  "HostOnlyALTERA\0" // IR(31217, 15)
  "HostOnlyINTEL\0" // IR(31232, 14)
  "WriteThroughINTEL\0" // IR(31246, 18)
  "WriteBackINTEL\0" // IR(31264, 15)
  "TensorView\0" // IR(31279, 11)
  "DecodeFunc\0" // IR(31290, 11)
  "DecodeVectorFunc\0" // IR(31301, 17)
  "Undefined\0" // IR(31318, 10)
  "NoneARM\0" // IR(31328, 8)
  "NontemporalARM\0" // IR(31336, 15)
  "OutOfBoundsValueARM\0" // IR(31351, 20)
  "MakeElementAvailableARM\0" // IR(31371, 24)
  "MakeElementVisibleARM\0" // IR(31395, 22)
  "NonPrivateElementARM\0" // IR(31417, 21)
  "Nop\0" // IR(31438, 4)
  "SPV_OPERAND_TYPE_TYPE_ID\0" // IR(31442, 25)
  "SPV_OPERAND_TYPE_RESULT_ID\0" // IR(31467, 27)
  "Undef\0" // IR(31494, 6)
  "SourceContinued\0" // IR(31500, 16)
  "SPV_OPERAND_TYPE_SOURCE_LANGUAGE\0" // IR(31516, 33)
  "SPV_OPERAND_TYPE_OPTIONAL_ID\0" // IR(31549, 29)
  "SPV_OPERAND_TYPE_OPTIONAL_LITERAL_STRING\0" // IR(31578, 41)
  "Source\0" // IR(31619, 7)
  "SourceExtension\0" // IR(31626, 16)
  "Name\0" // IR(31642, 5)
  "MemberName\0" // IR(31647, 11)
  "String\0" // IR(31658, 7)
  "Line\0" // IR(31665, 5)
  "Extension\0" // IR(31670, 10)
  "ExtInstImport\0" // IR(31680, 14)
  "SPV_OPERAND_TYPE_EXTENSION_INSTRUCTION_NUMBER\0" // IR(31694, 46)
  "ExtInst\0" // IR(31740, 8)
  "SPV_OPERAND_TYPE_ADDRESSING_MODEL\0" // IR(31748, 34)
  "SPV_OPERAND_TYPE_MEMORY_MODEL\0" // IR(31782, 30)
  "MemoryModel\0" // IR(31812, 12)
  "SPV_OPERAND_TYPE_EXECUTION_MODEL\0" // IR(31824, 33)
  "SPV_OPERAND_TYPE_VARIABLE_ID\0" // IR(31857, 29)
  "EntryPoint\0" // IR(31886, 11)
  "SPV_OPERAND_TYPE_EXECUTION_MODE\0" // IR(31897, 32)
  "ExecutionMode\0" // IR(31929, 14)
  "SPV_OPERAND_TYPE_CAPABILITY\0" // IR(31943, 28)
  "Capability\0" // IR(31971, 11)
  "TypeVoid\0" // IR(31982, 9)
  "TypeBool\0" // IR(31991, 9)
  "TypeInt\0" // IR(32000, 8)
  "SPV_OPERAND_TYPE_OPTIONAL_FPENCODING\0" // IR(32008, 37)
  "TypeFloat\0" // IR(32045, 10)
  "TypeVector\0" // IR(32055, 11)
  "TypeMatrix\0" // IR(32066, 11)
  "SPV_OPERAND_TYPE_DIMENSIONALITY\0" // IR(32077, 32)
  "SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT\0" // IR(32109, 38)
  "SPV_OPERAND_TYPE_OPTIONAL_ACCESS_QUALIFIER\0" // IR(32147, 43)
  "TypeImage\0" // IR(32190, 10)
  "TypeSampler\0" // IR(32200, 12)
  "TypeSampledImage\0" // IR(32212, 17)
  "TypeArray\0" // IR(32229, 10)
  "TypeRuntimeArray\0" // IR(32239, 17)
  "TypeStruct\0" // IR(32256, 11)
  "TypeOpaque\0" // IR(32267, 11)
  "SPV_OPERAND_TYPE_STORAGE_CLASS\0" // IR(32278, 31)
  "TypePointer\0" // IR(32309, 12)
  "TypeFunction\0" // IR(32321, 13)
  "TypeEvent\0" // IR(32334, 10)
  "TypeDeviceEvent\0" // IR(32344, 16)
  "TypeReserveId\0" // IR(32360, 14)
  "TypeQueue\0" // IR(32374, 10)
  "TypePipe\0" // IR(32384, 9)
  "TypeForwardPointer\0" // IR(32393, 19)
  "ConstantTrue\0" // IR(32412, 13)
  "ConstantFalse\0" // IR(32425, 14)
  "SPV_OPERAND_TYPE_TYPED_LITERAL_NUMBER\0" // IR(32439, 38)
  "ConstantComposite\0" // IR(32477, 18)
  "SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE\0" // IR(32495, 41)
  "SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE\0" // IR(32536, 37)
  "ConstantSampler\0" // IR(32573, 16)
  "ConstantNull\0" // IR(32589, 13)
  "SpecConstantTrue\0" // IR(32602, 17)
  "SpecConstantFalse\0" // IR(32619, 18)
  "SpecConstant\0" // IR(32637, 13)
  "SpecConstantComposite\0" // IR(32650, 22)
  "SPV_OPERAND_TYPE_SPEC_CONSTANT_OP_NUMBER\0" // IR(32672, 41)
  "SpecConstantOp\0" // IR(32713, 15)
  "SPV_OPERAND_TYPE_FUNCTION_CONTROL\0" // IR(32728, 34)
  "FunctionParameter\0" // IR(32762, 18)
  "FunctionEnd\0" // IR(32780, 12)
  "FunctionCall\0" // IR(32792, 13)
  "Variable\0" // IR(32805, 9)
  "ImageTexelPointer\0" // IR(32814, 18)
  "SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS\0" // IR(32832, 40)
  "Load\0" // IR(32872, 5)
  "Store\0" // IR(32877, 6)
  "CopyMemory\0" // IR(32883, 11)
  "CopyMemorySized\0" // IR(32894, 16)
  "AccessChain\0" // IR(32910, 12)
  "InBoundsAccessChain\0" // IR(32922, 20)
  "PtrAccessChain\0" // IR(32942, 15)
  "ArrayLength\0" // IR(32957, 12)
  "GenericPtrMemSemantics\0" // IR(32969, 23)
  "InBoundsPtrAccessChain\0" // IR(32992, 23)
  "SPV_OPERAND_TYPE_DECORATION\0" // IR(33015, 28)
  "Decorate\0" // IR(33043, 9)
  "MemberDecorate\0" // IR(33052, 15)
  "DecorationGroup\0" // IR(33067, 16)
  "GroupDecorate\0" // IR(33083, 14)
  "SPV_OPERAND_TYPE_VARIABLE_ID_LITERAL_INTEGER\0" // IR(33097, 45)
  "GroupMemberDecorate\0" // IR(33142, 20)
  "VectorExtractDynamic\0" // IR(33162, 21)
  "VectorInsertDynamic\0" // IR(33183, 20)
  "VectorShuffle\0" // IR(33203, 14)
  "CompositeConstruct\0" // IR(33217, 19)
  "CompositeExtract\0" // IR(33236, 17)
  "CompositeInsert\0" // IR(33253, 16)
  "CopyObject\0" // IR(33269, 11)
  "Transpose\0" // IR(33280, 10)
  "SampledImage\0" // IR(33290, 13)
  "SPV_OPERAND_TYPE_OPTIONAL_IMAGE\0" // IR(33303, 32)
  "ImageSampleImplicitLod\0" // IR(33335, 23)
  "SPV_OPERAND_TYPE_IMAGE\0" // IR(33358, 23)
  "ImageSampleExplicitLod\0" // IR(33381, 23)
  "ImageSampleDrefImplicitLod\0" // IR(33404, 27)
  "ImageSampleDrefExplicitLod\0" // IR(33431, 27)
  "ImageSampleProjImplicitLod\0" // IR(33458, 27)
  "ImageSampleProjExplicitLod\0" // IR(33485, 27)
  "ImageSampleProjDrefImplicitLod\0" // IR(33512, 31)
  "ImageSampleProjDrefExplicitLod\0" // IR(33543, 31)
  "ImageFetch\0" // IR(33574, 11)
  "ImageGather\0" // IR(33585, 12)
  "ImageDrefGather\0" // IR(33597, 16)
  "ImageRead\0" // IR(33613, 10)
  "ImageWrite\0" // IR(33623, 11)
  "ImageQueryFormat\0" // IR(33634, 17)
  "ImageQueryOrder\0" // IR(33651, 16)
  "ImageQuerySizeLod\0" // IR(33667, 18)
  "ImageQuerySize\0" // IR(33685, 15)
  "ImageQueryLod\0" // IR(33700, 14)
  "ImageQueryLevels\0" // IR(33714, 17)
  "ImageQuerySamples\0" // IR(33731, 18)
  "ConvertFToU\0" // IR(33749, 12)
  "ConvertFToS\0" // IR(33761, 12)
  "ConvertSToF\0" // IR(33773, 12)
  "ConvertUToF\0" // IR(33785, 12)
  "UConvert\0" // IR(33797, 9)
  "SConvert\0" // IR(33806, 9)
  "FConvert\0" // IR(33815, 9)
  "QuantizeToF16\0" // IR(33824, 14)
  "ConvertPtrToU\0" // IR(33838, 14)
  "SatConvertSToU\0" // IR(33852, 15)
  "SatConvertUToS\0" // IR(33867, 15)
  "ConvertUToPtr\0" // IR(33882, 14)
  "PtrCastToGeneric\0" // IR(33896, 17)
  "GenericCastToPtr\0" // IR(33913, 17)
  "GenericCastToPtrExplicit\0" // IR(33930, 25)
  "Bitcast\0" // IR(33955, 8)
  "SNegate\0" // IR(33963, 8)
  "FNegate\0" // IR(33971, 8)
  "IAdd\0" // IR(33979, 5)
  "FAdd\0" // IR(33984, 5)
  "ISub\0" // IR(33989, 5)
  "FSub\0" // IR(33994, 5)
  "IMul\0" // IR(33999, 5)
  "FMul\0" // IR(34004, 5)
  "UDiv\0" // IR(34009, 5)
  "SDiv\0" // IR(34014, 5)
  "FDiv\0" // IR(34019, 5)
  "UMod\0" // IR(34024, 5)
  "SRem\0" // IR(34029, 5)
  "SMod\0" // IR(34034, 5)
  "FRem\0" // IR(34039, 5)
  "FMod\0" // IR(34044, 5)
  "VectorTimesScalar\0" // IR(34049, 18)
  "MatrixTimesScalar\0" // IR(34067, 18)
  "VectorTimesMatrix\0" // IR(34085, 18)
  "MatrixTimesVector\0" // IR(34103, 18)
  "MatrixTimesMatrix\0" // IR(34121, 18)
  "OuterProduct\0" // IR(34139, 13)
  "Dot\0" // IR(34152, 4)
  "IAddCarry\0" // IR(34156, 10)
  "ISubBorrow\0" // IR(34166, 11)
  "UMulExtended\0" // IR(34177, 13)
  "SMulExtended\0" // IR(34190, 13)
  "Any\0" // IR(34203, 4)
  "All\0" // IR(34207, 4)
  "IsNan\0" // IR(34211, 6)
  "IsInf\0" // IR(34217, 6)
  "IsFinite\0" // IR(34223, 9)
  "IsNormal\0" // IR(34232, 9)
  "SignBitSet\0" // IR(34241, 11)
  "LessOrGreater\0" // IR(34252, 14)
  "Ordered\0" // IR(34266, 8)
  "Unordered\0" // IR(34274, 10)
  "LogicalEqual\0" // IR(34284, 13)
  "LogicalNotEqual\0" // IR(34297, 16)
  "LogicalOr\0" // IR(34313, 10)
  "LogicalAnd\0" // IR(34323, 11)
  "LogicalNot\0" // IR(34334, 11)
  "Select\0" // IR(34345, 7)
  "IEqual\0" // IR(34352, 7)
  "INotEqual\0" // IR(34359, 10)
  "UGreaterThan\0" // IR(34369, 13)
  "SGreaterThan\0" // IR(34382, 13)
  "UGreaterThanEqual\0" // IR(34395, 18)
  "SGreaterThanEqual\0" // IR(34413, 18)
  "ULessThan\0" // IR(34431, 10)
  "SLessThan\0" // IR(34441, 10)
  "ULessThanEqual\0" // IR(34451, 15)
  "SLessThanEqual\0" // IR(34466, 15)
  "FOrdEqual\0" // IR(34481, 10)
  "FUnordEqual\0" // IR(34491, 12)
  "FOrdNotEqual\0" // IR(34503, 13)
  "FUnordNotEqual\0" // IR(34516, 15)
  "FOrdLessThan\0" // IR(34531, 13)
  "FUnordLessThan\0" // IR(34544, 15)
  "FOrdGreaterThan\0" // IR(34559, 16)
  "FUnordGreaterThan\0" // IR(34575, 18)
  "FOrdLessThanEqual\0" // IR(34593, 18)
  "FUnordLessThanEqual\0" // IR(34611, 20)
  "FOrdGreaterThanEqual\0" // IR(34631, 21)
  "FUnordGreaterThanEqual\0" // IR(34652, 23)
  "ShiftRightLogical\0" // IR(34675, 18)
  "ShiftRightArithmetic\0" // IR(34693, 21)
  "ShiftLeftLogical\0" // IR(34714, 17)
  "BitwiseOr\0" // IR(34731, 10)
  "BitwiseXor\0" // IR(34741, 11)
  "BitwiseAnd\0" // IR(34752, 11)
  "Not\0" // IR(34763, 4)
  "BitFieldInsert\0" // IR(34767, 15)
  "BitFieldSExtract\0" // IR(34782, 17)
  "BitFieldUExtract\0" // IR(34799, 17)
  "BitReverse\0" // IR(34816, 11)
  "BitCount\0" // IR(34827, 9)
  "DPdx\0" // IR(34836, 5)
  "DPdy\0" // IR(34841, 5)
  "Fwidth\0" // IR(34846, 7)
  "DPdxFine\0" // IR(34853, 9)
  "DPdyFine\0" // IR(34862, 9)
  "FwidthFine\0" // IR(34871, 11)
  "DPdxCoarse\0" // IR(34882, 11)
  "DPdyCoarse\0" // IR(34893, 11)
  "FwidthCoarse\0" // IR(34904, 13)
  "EmitVertex\0" // IR(34917, 11)
  "EndPrimitive\0" // IR(34928, 13)
  "EmitStreamVertex\0" // IR(34941, 17)
  "EndStreamPrimitive\0" // IR(34958, 19)
  "SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID\0" // IR(34977, 37)
  "ControlBarrier\0" // IR(35014, 15)
  "MemoryBarrier\0" // IR(35029, 14)
  "AtomicLoad\0" // IR(35043, 11)
  "AtomicStore\0" // IR(35054, 12)
  "AtomicExchange\0" // IR(35066, 15)
  "AtomicCompareExchange\0" // IR(35081, 22)
  "AtomicCompareExchangeWeak\0" // IR(35103, 26)
  "AtomicIIncrement\0" // IR(35129, 17)
  "AtomicIDecrement\0" // IR(35146, 17)
  "AtomicIAdd\0" // IR(35163, 11)
  "AtomicISub\0" // IR(35174, 11)
  "AtomicSMin\0" // IR(35185, 11)
  "AtomicUMin\0" // IR(35196, 11)
  "AtomicSMax\0" // IR(35207, 11)
  "AtomicUMax\0" // IR(35218, 11)
  "AtomicAnd\0" // IR(35229, 10)
  "AtomicOr\0" // IR(35239, 9)
  "AtomicXor\0" // IR(35248, 10)
  "Phi\0" // IR(35258, 4)
  "SPV_OPERAND_TYPE_LOOP_CONTROL\0" // IR(35262, 30)
  "LoopMerge\0" // IR(35292, 10)
  "SPV_OPERAND_TYPE_SELECTION_CONTROL\0" // IR(35302, 35)
  "SelectionMerge\0" // IR(35337, 15)
  "Label\0" // IR(35352, 6)
  "Branch\0" // IR(35358, 7)
  "BranchConditional\0" // IR(35365, 18)
  "SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER_ID\0" // IR(35383, 45)
  "Switch\0" // IR(35428, 7)
  "Kill\0" // IR(35435, 5)
  "Return\0" // IR(35440, 7)
  "ReturnValue\0" // IR(35447, 12)
  "Unreachable\0" // IR(35459, 12)
  "LifetimeStart\0" // IR(35471, 14)
  "LifetimeStop\0" // IR(35485, 13)
  "GroupAsyncCopy\0" // IR(35498, 15)
  "GroupWaitEvents\0" // IR(35513, 16)
  "GroupAll\0" // IR(35529, 9)
  "GroupAny\0" // IR(35538, 9)
  "GroupBroadcast\0" // IR(35547, 15)
  "SPV_OPERAND_TYPE_GROUP_OPERATION\0" // IR(35562, 33)
  "GroupIAdd\0" // IR(35595, 10)
  "GroupFAdd\0" // IR(35605, 10)
  "GroupFMin\0" // IR(35615, 10)
  "GroupUMin\0" // IR(35625, 10)
  "GroupSMin\0" // IR(35635, 10)
  "GroupFMax\0" // IR(35645, 10)
  "GroupUMax\0" // IR(35655, 10)
  "GroupSMax\0" // IR(35665, 10)
  "ReadPipe\0" // IR(35675, 9)
  "WritePipe\0" // IR(35684, 10)
  "ReservedReadPipe\0" // IR(35694, 17)
  "ReservedWritePipe\0" // IR(35711, 18)
  "ReserveReadPipePackets\0" // IR(35729, 23)
  "ReserveWritePipePackets\0" // IR(35752, 24)
  "CommitReadPipe\0" // IR(35776, 15)
  "CommitWritePipe\0" // IR(35791, 16)
  "IsValidReserveId\0" // IR(35807, 17)
  "GetNumPipePackets\0" // IR(35824, 18)
  "GetMaxPipePackets\0" // IR(35842, 18)
  "GroupReserveReadPipePackets\0" // IR(35860, 28)
  "GroupReserveWritePipePackets\0" // IR(35888, 29)
  "GroupCommitReadPipe\0" // IR(35917, 20)
  "GroupCommitWritePipe\0" // IR(35937, 21)
  "EnqueueMarker\0" // IR(35958, 14)
  "EnqueueKernel\0" // IR(35972, 14)
  "GetKernelNDrangeSubGroupCount\0" // IR(35986, 30)
  "GetKernelNDrangeMaxSubGroupSize\0" // IR(36016, 32)
  "GetKernelWorkGroupSize\0" // IR(36048, 23)
  "GetKernelPreferredWorkGroupSizeMultiple\0" // IR(36071, 40)
  "RetainEvent\0" // IR(36111, 12)
  "ReleaseEvent\0" // IR(36123, 13)
  "CreateUserEvent\0" // IR(36136, 16)
  "IsValidEvent\0" // IR(36152, 13)
  "SetUserEventStatus\0" // IR(36165, 19)
  "CaptureEventProfilingInfo\0" // IR(36184, 26)
  "GetDefaultQueue\0" // IR(36210, 16)
  "BuildNDRange\0" // IR(36226, 13)
  "ImageSparseSampleImplicitLod\0" // IR(36239, 29)
  "ImageSparseSampleExplicitLod\0" // IR(36268, 29)
  "ImageSparseSampleDrefImplicitLod\0" // IR(36297, 33)
  "ImageSparseSampleDrefExplicitLod\0" // IR(36330, 33)
  "ImageSparseSampleProjImplicitLod\0" // IR(36363, 33)
  "ImageSparseSampleProjExplicitLod\0" // IR(36396, 33)
  "ImageSparseSampleProjDrefImplicitLod\0" // IR(36429, 37)
  "ImageSparseSampleProjDrefExplicitLod\0" // IR(36466, 37)
  "ImageSparseFetch\0" // IR(36503, 17)
  "ImageSparseGather\0" // IR(36520, 18)
  "ImageSparseDrefGather\0" // IR(36538, 22)
  "ImageSparseTexelsResident\0" // IR(36560, 26)
  "NoLine\0" // IR(36586, 7)
  "AtomicFlagTestAndSet\0" // IR(36593, 21)
  "AtomicFlagClear\0" // IR(36614, 16)
  "ImageSparseRead\0" // IR(36630, 16)
  "SizeOf\0" // IR(36646, 7)
  "TypePipeStorage\0" // IR(36653, 16)
  "ConstantPipeStorage\0" // IR(36669, 20)
  "CreatePipeFromPipeStorage\0" // IR(36689, 26)
  "GetKernelLocalSizeForSubgroupCount\0" // IR(36715, 35)
  "GetKernelMaxNumSubgroups\0" // IR(36750, 25)
  "TypeNamedBarrier\0" // IR(36775, 17)
  "NamedBarrierInitialize\0" // IR(36792, 23)
  "MemoryNamedBarrier\0" // IR(36815, 19)
  "ModuleProcessed\0" // IR(36834, 16)
  "ExecutionModeId\0" // IR(36850, 16)
  "DecorateId\0" // IR(36866, 11)
  "GroupNonUniformElect\0" // IR(36877, 21)
  "GroupNonUniformAll\0" // IR(36898, 19)
  "GroupNonUniformAny\0" // IR(36917, 19)
  "GroupNonUniformAllEqual\0" // IR(36936, 24)
  "GroupNonUniformBroadcast\0" // IR(36960, 25)
  "GroupNonUniformBroadcastFirst\0" // IR(36985, 30)
  "GroupNonUniformInverseBallot\0" // IR(37015, 29)
  "GroupNonUniformBallotBitExtract\0" // IR(37044, 32)
  "GroupNonUniformBallotBitCount\0" // IR(37076, 30)
  "GroupNonUniformBallotFindLSB\0" // IR(37106, 29)
  "GroupNonUniformBallotFindMSB\0" // IR(37135, 29)
  "GroupNonUniformShuffleXor\0" // IR(37164, 26)
  "GroupNonUniformShuffleUp\0" // IR(37190, 25)
  "GroupNonUniformShuffleDown\0" // IR(37215, 27)
  "GroupNonUniformIAdd\0" // IR(37242, 20)
  "GroupNonUniformFAdd\0" // IR(37262, 20)
  "GroupNonUniformIMul\0" // IR(37282, 20)
  "GroupNonUniformFMul\0" // IR(37302, 20)
  "GroupNonUniformSMin\0" // IR(37322, 20)
  "GroupNonUniformUMin\0" // IR(37342, 20)
  "GroupNonUniformFMin\0" // IR(37362, 20)
  "GroupNonUniformSMax\0" // IR(37382, 20)
  "GroupNonUniformUMax\0" // IR(37402, 20)
  "GroupNonUniformFMax\0" // IR(37422, 20)
  "GroupNonUniformBitwiseAnd\0" // IR(37442, 26)
  "GroupNonUniformBitwiseOr\0" // IR(37468, 25)
  "GroupNonUniformBitwiseXor\0" // IR(37493, 26)
  "GroupNonUniformLogicalAnd\0" // IR(37519, 26)
  "GroupNonUniformLogicalOr\0" // IR(37545, 25)
  "GroupNonUniformLogicalXor\0" // IR(37570, 26)
  "GroupNonUniformQuadBroadcast\0" // IR(37596, 29)
  "GroupNonUniformQuadSwap\0" // IR(37625, 24)
  "CopyLogical\0" // IR(37649, 12)
  "PtrEqual\0" // IR(37661, 9)
  "PtrNotEqual\0" // IR(37670, 12)
  "PtrDiff\0" // IR(37682, 8)
  "ColorAttachmentReadEXT\0" // IR(37690, 23)
  "DepthAttachmentReadEXT\0" // IR(37713, 23)
  "StencilAttachmentReadEXT\0" // IR(37736, 25)
  "TypeTensorARM\0" // IR(37761, 14)
  "SPV_OPERAND_TYPE_OPTIONAL_TENSOR_OPERANDS\0" // IR(37775, 42)
  "TensorReadARM\0" // IR(37817, 14)
  "TensorWriteARM\0" // IR(37831, 15)
  "TensorQuerySizeARM\0" // IR(37846, 19)
  "GraphConstantARM\0" // IR(37865, 17)
  "GraphEntryPointARM\0" // IR(37882, 19)
  "GraphInputARM\0" // IR(37901, 14)
  "GraphSetOutputARM\0" // IR(37915, 18)
  "GraphEndARM\0" // IR(37933, 12)
  "TypeGraphARM\0" // IR(37945, 13)
  "TerminateInvocation\0" // IR(37958, 20)
  "TypeUntypedPointerKHR\0" // IR(37978, 22)
  "UntypedVariableKHR\0" // IR(38000, 19)
  "UntypedAccessChainKHR\0" // IR(38019, 22)
  "UntypedInBoundsAccessChainKHR\0" // IR(38041, 30)
  "SubgroupFirstInvocationKHR\0" // IR(38071, 27)
  "UntypedPtrAccessChainKHR\0" // IR(38098, 25)
  "UntypedInBoundsPtrAccessChainKHR\0" // IR(38123, 33)
  "UntypedArrayLengthKHR\0" // IR(38156, 22)
  "UntypedPrefetchKHR\0" // IR(38178, 19)
  "FmaKHR\0" // IR(38197, 7)
  "SubgroupAllKHR\0" // IR(38204, 15)
  "SubgroupAnyKHR\0" // IR(38219, 15)
  "SubgroupAllEqualKHR\0" // IR(38234, 20)
  "SubgroupReadInvocationKHR\0" // IR(38254, 26)
  "ExtInstWithForwardRefsKHR\0" // IR(38280, 26)
  "UntypedGroupAsyncCopyKHR\0" // IR(38306, 25)
  "TraceRayKHR\0" // IR(38331, 12)
  "ExecuteCallableKHR\0" // IR(38343, 19)
  "ConvertUToAccelerationStructureKHR\0" // IR(38362, 35)
  "IgnoreIntersectionKHR\0" // IR(38397, 22)
  "TerminateRayKHR\0" // IR(38419, 16)
  "SPV_OPERAND_TYPE_OPTIONAL_PACKED_VECTOR_FORMAT\0" // IR(38435, 47)
  "SDot\0" // IR(38482, 5)
  "SDotKHR\0" // IR(38487, 8)
  "UDot\0" // IR(38495, 5)
  "UDotKHR\0" // IR(38500, 8)
  "SUDot\0" // IR(38508, 6)
  "SUDotKHR\0" // IR(38514, 9)
  "SDotAccSat\0" // IR(38523, 11)
  "SDotAccSatKHR\0" // IR(38534, 14)
  "UDotAccSat\0" // IR(38548, 11)
  "UDotAccSatKHR\0" // IR(38559, 14)
  "SUDotAccSat\0" // IR(38573, 12)
  "SUDotAccSatKHR\0" // IR(38585, 15)
  "TypeCooperativeMatrixKHR\0" // IR(38600, 25)
  "CooperativeMatrixLoadKHR\0" // IR(38625, 25)
  "CooperativeMatrixStoreKHR\0" // IR(38650, 26)
  "SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS\0" // IR(38676, 54)
  "CooperativeMatrixMulAddKHR\0" // IR(38730, 27)
  "CooperativeMatrixLengthKHR\0" // IR(38757, 27)
  "ConstantCompositeReplicateEXT\0" // IR(38784, 30)
  "SpecConstantCompositeReplicateEXT\0" // IR(38814, 34)
  "CompositeConstructReplicateEXT\0" // IR(38848, 31)
  "TypeRayQueryKHR\0" // IR(38879, 16)
  "RayQueryInitializeKHR\0" // IR(38895, 22)
  "RayQueryTerminateKHR\0" // IR(38917, 21)
  "RayQueryGenerateIntersectionKHR\0" // IR(38938, 32)
  "RayQueryConfirmIntersectionKHR\0" // IR(38970, 31)
  "RayQueryProceedKHR\0" // IR(39001, 19)
  "RayQueryGetIntersectionTypeKHR\0" // IR(39020, 31)
  "ImageSampleWeightedQCOM\0" // IR(39051, 24)
  "ImageBoxFilterQCOM\0" // IR(39075, 19)
  "ImageBlockMatchSSDQCOM\0" // IR(39094, 23)
  "ImageBlockMatchSADQCOM\0" // IR(39117, 23)
  "BitCastArrayQCOM\0" // IR(39140, 17)
  "ImageBlockMatchWindowSSDQCOM\0" // IR(39157, 29)
  "ImageBlockMatchWindowSADQCOM\0" // IR(39186, 29)
  "ImageBlockMatchGatherSSDQCOM\0" // IR(39215, 29)
  "ImageBlockMatchGatherSADQCOM\0" // IR(39244, 29)
  "SPV_OPERAND_TYPE_ACCESS_SHAPE\0" // IR(39273, 30)
  "ImageVectorReadQCOM\0" // IR(39303, 20)
  "ImageVectorWriteQCOM\0" // IR(39323, 21)
  "CompositeConstructCoopMatQCOM\0" // IR(39344, 30)
  "CompositeExtractCoopMatQCOM\0" // IR(39374, 28)
  "ExtractSubArrayQCOM\0" // IR(39402, 20)
  "ImageGatherQCOM\0" // IR(39422, 16)
  "GroupIAddNonUniformAMD\0" // IR(39438, 23)
  "GroupFAddNonUniformAMD\0" // IR(39461, 23)
  "GroupFMinNonUniformAMD\0" // IR(39484, 23)
  "GroupUMinNonUniformAMD\0" // IR(39507, 23)
  "GroupSMinNonUniformAMD\0" // IR(39530, 23)
  "GroupFMaxNonUniformAMD\0" // IR(39553, 23)
  "GroupUMaxNonUniformAMD\0" // IR(39576, 23)
  "GroupSMaxNonUniformAMD\0" // IR(39599, 23)
  "FragmentMaskFetchAMD\0" // IR(39622, 21)
  "FragmentFetchAMD\0" // IR(39643, 17)
  "ReadClockKHR\0" // IR(39660, 13)
  "AllocateNodePayloadsAMDX\0" // IR(39673, 25)
  "EnqueueNodePayloadsAMDX\0" // IR(39698, 24)
  "TypeNodePayloadArrayAMDX\0" // IR(39722, 25)
  "FinishWritingNodePayloadAMDX\0" // IR(39747, 29)
  "NodePayloadArrayLengthAMDX\0" // IR(39776, 27)
  "IsNodePayloadValidAMDX\0" // IR(39803, 23)
  "ConstantStringAMDX\0" // IR(39826, 19)
  "SpecConstantStringAMDX\0" // IR(39845, 23)
  "GroupNonUniformQuadAllKHR\0" // IR(39868, 26)
  "GroupNonUniformQuadAnyKHR\0" // IR(39894, 26)
  "TypeBufferEXT\0" // IR(39920, 14)
  "BufferPointerEXT\0" // IR(39934, 17)
  "UntypedImageTexelPointerEXT\0" // IR(39951, 28)
  "MemberDecorateIdEXT\0" // IR(39979, 20)
  "ConstantSizeOfEXT\0" // IR(39999, 18)
  "SpecConstantDataKHR\0" // IR(40017, 20)
  "PoisonKHR\0" // IR(40037, 10)
  "FreezeKHR\0" // IR(40047, 10)
  "GetInstanceCustomIndexAtLevelAMDX\0" // IR(40057, 34)
  "GetInstanceIdAtLevelAMDX\0" // IR(40091, 25)
  "GetObjectToWorldAtLevelAMDX\0" // IR(40116, 28)
  "GetWorldToObjectAtLevelAMDX\0" // IR(40144, 28)
  "RayQueryGetIntersectionInstanceLevelAMDX\0" // IR(40172, 41)
  "RayQueryGetIntersectionInstanceCustomIndexAtLevelAMDX\0" // IR(40213, 54)
  "RayQueryGetIntersectionInstanceIdAtLevelAMDX\0" // IR(40267, 45)
  "RayQueryGetIntersectionObjectToWorldAtLevelAMDX\0" // IR(40312, 48)
  "RayQueryGetIntersectionWorldToObjectAtLevelAMDX\0" // IR(40360, 48)
  "HitObjectRecordHitMotionNV\0" // IR(40408, 27)
  "HitObjectRecordHitWithIndexMotionNV\0" // IR(40435, 36)
  "HitObjectRecordMissMotionNV\0" // IR(40471, 28)
  "HitObjectGetWorldToObjectNV\0" // IR(40499, 28)
  "HitObjectGetObjectToWorldNV\0" // IR(40527, 28)
  "HitObjectGetObjectRayDirectionNV\0" // IR(40555, 33)
  "HitObjectGetObjectRayOriginNV\0" // IR(40588, 30)
  "HitObjectTraceRayMotionNV\0" // IR(40618, 26)
  "HitObjectGetShaderRecordBufferHandleNV\0" // IR(40644, 39)
  "HitObjectGetShaderBindingTableRecordIndexNV\0" // IR(40683, 44)
  "HitObjectRecordEmptyNV\0" // IR(40727, 23)
  "HitObjectTraceRayNV\0" // IR(40750, 20)
  "HitObjectRecordHitNV\0" // IR(40770, 21)
  "HitObjectRecordHitWithIndexNV\0" // IR(40791, 30)
  "HitObjectRecordMissNV\0" // IR(40821, 22)
  "HitObjectExecuteShaderNV\0" // IR(40843, 25)
  "HitObjectGetCurrentTimeNV\0" // IR(40868, 26)
  "HitObjectGetAttributesNV\0" // IR(40894, 25)
  "HitObjectGetHitKindNV\0" // IR(40919, 22)
  "HitObjectGetPrimitiveIndexNV\0" // IR(40941, 29)
  "HitObjectGetGeometryIndexNV\0" // IR(40970, 28)
  "HitObjectGetInstanceIdNV\0" // IR(40998, 25)
  "HitObjectGetInstanceCustomIndexNV\0" // IR(41023, 34)
  "HitObjectGetWorldRayDirectionNV\0" // IR(41057, 32)
  "HitObjectGetWorldRayOriginNV\0" // IR(41089, 29)
  "HitObjectGetRayTMaxNV\0" // IR(41118, 22)
  "HitObjectGetRayTMinNV\0" // IR(41140, 22)
  "HitObjectIsEmptyNV\0" // IR(41162, 19)
  "HitObjectIsHitNV\0" // IR(41181, 17)
  "HitObjectIsMissNV\0" // IR(41198, 18)
  "ReorderThreadWithHitObjectNV\0" // IR(41216, 29)
  "ReorderThreadWithHintNV\0" // IR(41245, 24)
  "TypeHitObjectNV\0" // IR(41269, 16)
  "ImageSampleFootprintNV\0" // IR(41285, 23)
  "TypeVectorIdEXT\0" // IR(41308, 16)
  "TypeCooperativeVectorNV\0" // IR(41324, 24)
  "CooperativeVectorMatrixMulNV\0" // IR(41348, 29)
  "CooperativeVectorOuterProductAccumulateNV\0" // IR(41377, 42)
  "CooperativeVectorReduceSumAccumulateNV\0" // IR(41419, 39)
  "CooperativeVectorMatrixMulAddNV\0" // IR(41458, 32)
  "CooperativeMatrixConvertUseEXT\0" // IR(41490, 31)
  "CooperativeMatrixConvertNV\0" // IR(41521, 27)
  "EmitMeshTasksEXT\0" // IR(41548, 17)
  "SetMeshOutputsEXT\0" // IR(41565, 18)
  "GroupNonUniformPartitionEXT\0" // IR(41583, 28)
  "GroupNonUniformPartitionNV\0" // IR(41611, 27)
  "WritePackedPrimitiveIndices4x8NV\0" // IR(41638, 33)
  "FetchMicroTriangleVertexPositionNV\0" // IR(41671, 35)
  "FetchMicroTriangleVertexBarycentricNV\0" // IR(41706, 38)
  "CooperativeVectorLoadNV\0" // IR(41744, 24)
  "CooperativeVectorStoreNV\0" // IR(41768, 25)
  "HitObjectRecordFromQueryEXT\0" // IR(41793, 28)
  "HitObjectRecordMissEXT\0" // IR(41821, 23)
  "HitObjectRecordMissMotionEXT\0" // IR(41844, 29)
  "HitObjectGetIntersectionTriangleVertexPositionsEXT\0" // IR(41873, 51)
  "HitObjectGetRayFlagsEXT\0" // IR(41924, 24)
  "HitObjectSetShaderBindingTableRecordIndexEXT\0" // IR(41948, 45)
  "HitObjectReorderExecuteShaderEXT\0" // IR(41993, 33)
  "HitObjectTraceReorderExecuteEXT\0" // IR(42026, 32)
  "HitObjectTraceMotionReorderExecuteEXT\0" // IR(42058, 38)
  "TypeHitObjectEXT\0" // IR(42096, 17)
  "ReorderThreadWithHintEXT\0" // IR(42113, 25)
  "ReorderThreadWithHitObjectEXT\0" // IR(42138, 30)
  "HitObjectTraceRayEXT\0" // IR(42168, 21)
  "HitObjectTraceRayMotionEXT\0" // IR(42189, 27)
  "HitObjectRecordEmptyEXT\0" // IR(42216, 24)
  "HitObjectExecuteShaderEXT\0" // IR(42240, 26)
  "HitObjectGetCurrentTimeEXT\0" // IR(42266, 27)
  "HitObjectGetAttributesEXT\0" // IR(42293, 26)
  "HitObjectGetHitKindEXT\0" // IR(42319, 23)
  "HitObjectGetPrimitiveIndexEXT\0" // IR(42342, 30)
  "HitObjectGetGeometryIndexEXT\0" // IR(42372, 29)
  "HitObjectGetInstanceIdEXT\0" // IR(42401, 26)
  "HitObjectGetInstanceCustomIndexEXT\0" // IR(42427, 35)
  "HitObjectGetObjectRayOriginEXT\0" // IR(42462, 31)
  "HitObjectGetObjectRayDirectionEXT\0" // IR(42493, 34)
  "HitObjectGetWorldRayDirectionEXT\0" // IR(42527, 33)
  "HitObjectGetWorldRayOriginEXT\0" // IR(42560, 30)
  "HitObjectGetObjectToWorldEXT\0" // IR(42590, 29)
  "HitObjectGetWorldToObjectEXT\0" // IR(42619, 29)
  "HitObjectGetRayTMaxEXT\0" // IR(42648, 23)
  "ReportIntersectionKHR\0" // IR(42671, 22)
  "ReportIntersectionNV\0" // IR(42693, 21)
  "IgnoreIntersectionNV\0" // IR(42714, 21)
  "TerminateRayNV\0" // IR(42735, 15)
  "TraceNV\0" // IR(42750, 8)
  "TraceMotionNV\0" // IR(42758, 14)
  "TraceRayMotionNV\0" // IR(42772, 17)
  "RayQueryGetIntersectionTriangleVertexPositionsKHR\0" // IR(42789, 50)
  "TypeAccelerationStructureKHR\0" // IR(42839, 29)
  "TypeAccelerationStructureNV\0" // IR(42868, 28)
  "ExecuteCallableNV\0" // IR(42896, 18)
  "RayQueryGetIntersectionClusterIdNV\0" // IR(42914, 35)
  "RayQueryGetClusterIdNV\0" // IR(42949, 23)
  "HitObjectGetClusterIdNV\0" // IR(42972, 24)
  "HitObjectGetRayTMinEXT\0" // IR(42996, 23)
  "HitObjectGetShaderBindingTableRecordIndexEXT\0" // IR(43019, 45)
  "HitObjectGetShaderRecordBufferHandleEXT\0" // IR(43064, 40)
  "HitObjectIsEmptyEXT\0" // IR(43104, 20)
  "HitObjectIsHitEXT\0" // IR(43124, 18)
  "HitObjectIsMissEXT\0" // IR(43142, 19)
  "TypeCooperativeMatrixNV\0" // IR(43161, 24)
  "CooperativeMatrixLoadNV\0" // IR(43185, 24)
  "CooperativeMatrixStoreNV\0" // IR(43209, 25)
  "CooperativeMatrixMulAddNV\0" // IR(43234, 26)
  "CooperativeMatrixLengthNV\0" // IR(43260, 26)
  "BeginInvocationInterlockEXT\0" // IR(43286, 28)
  "EndInvocationInterlockEXT\0" // IR(43314, 26)
  "SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE\0" // IR(43340, 43)
  "CooperativeMatrixReduceEXT\0" // IR(43383, 27)
  "CooperativeMatrixReduceNV\0" // IR(43410, 26)
  "SPV_OPERAND_TYPE_MEMORY_ACCESS\0" // IR(43436, 31)
  "SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS\0" // IR(43467, 44)
  "CooperativeMatrixLoadTensorNV\0" // IR(43511, 30)
  "CooperativeMatrixStoreTensorNV\0" // IR(43541, 31)
  "CooperativeMatrixPerElementOpEXT\0" // IR(43572, 33)
  "CooperativeMatrixPerElementOpNV\0" // IR(43605, 32)
  "TypeTensorLayoutNV\0" // IR(43637, 19)
  "TypeTensorViewNV\0" // IR(43656, 17)
  "CreateTensorLayoutNV\0" // IR(43673, 21)
  "TensorLayoutSetDimensionNV\0" // IR(43694, 27)
  "TensorLayoutSetStrideNV\0" // IR(43721, 24)
  "TensorLayoutSliceNV\0" // IR(43745, 20)
  "TensorLayoutSetClampValueNV\0" // IR(43765, 28)
  "CreateTensorViewNV\0" // IR(43793, 19)
  "TensorViewSetDimensionNV\0" // IR(43812, 25)
  "TensorViewSetStrideNV\0" // IR(43837, 22)
  "IsHelperInvocationEXT\0" // IR(43859, 22)
  "TensorViewSetClipNV\0" // IR(43881, 20)
  "TensorLayoutSetBlockSizeNV\0" // IR(43901, 27)
  "TypeCooperativeVectorMatrixEXT\0" // IR(43928, 31)
  "CooperativeMatrixTransposeNV\0" // IR(43959, 29)
  "ConvertUToImageNV\0" // IR(43988, 18)
  "ConvertUToSamplerNV\0" // IR(44006, 20)
  "ConvertImageToUNV\0" // IR(44026, 18)
  "ConvertSamplerToUNV\0" // IR(44044, 20)
  "ConvertUToSampledImageNV\0" // IR(44064, 25)
  "ConvertSampledImageToUNV\0" // IR(44089, 25)
  "SamplerImageAddressingModeNV\0" // IR(44114, 29)
  "SPV_OPERAND_TYPE_OPTIONAL_RAW_ACCESS_CHAIN_OPERANDS\0" // IR(44143, 52)
  "RawAccessChainNV\0" // IR(44195, 17)
  "RayQueryGetIntersectionSpherePositionNV\0" // IR(44212, 40)
  "RayQueryGetIntersectionSphereRadiusNV\0" // IR(44252, 38)
  "RayQueryGetIntersectionLSSPositionsNV\0" // IR(44290, 38)
  "RayQueryGetIntersectionLSSRadiiNV\0" // IR(44328, 34)
  "RayQueryGetIntersectionLSSHitValueNV\0" // IR(44362, 37)
  "HitObjectGetSpherePositionNV\0" // IR(44399, 29)
  "HitObjectGetSphereRadiusNV\0" // IR(44428, 27)
  "HitObjectGetLSSPositionsNV\0" // IR(44455, 27)
  "HitObjectGetLSSRadiiNV\0" // IR(44482, 23)
  "HitObjectIsSphereHitNV\0" // IR(44505, 23)
  "HitObjectIsLSSHitNV\0" // IR(44528, 20)
  "RayQueryIsSphereHitNV\0" // IR(44548, 22)
  "RayQueryIsLSSHitNV\0" // IR(44570, 19)
  "CooperativeVectorMatrixLoadEXT\0" // IR(44589, 31)
  "CooperativeVectorMatrixMulEXT\0" // IR(44620, 30)
  "CooperativeVectorMatrixMulAddEXT\0" // IR(44650, 33)
  "CooperativeVectorOuterProductEXT\0" // IR(44683, 33)
  "CooperativeVectorMatrixAccumulateEXT\0" // IR(44716, 37)
  "SubgroupShuffleDownINTEL\0" // IR(44753, 25)
  "SubgroupShuffleUpINTEL\0" // IR(44778, 23)
  "SubgroupShuffleXorINTEL\0" // IR(44801, 24)
  "SubgroupBlockReadINTEL\0" // IR(44825, 23)
  "SubgroupBlockWriteINTEL\0" // IR(44848, 24)
  "SubgroupImageBlockReadINTEL\0" // IR(44872, 28)
  "SubgroupImageBlockWriteINTEL\0" // IR(44900, 29)
  "SubgroupImageMediaBlockReadINTEL\0" // IR(44929, 33)
  "SubgroupImageMediaBlockWriteINTEL\0" // IR(44962, 34)
  "UCountLeadingZerosINTEL\0" // IR(44996, 24)
  "UCountTrailingZerosINTEL\0" // IR(45020, 25)
  "AbsISubINTEL\0" // IR(45045, 13)
  "AbsUSubINTEL\0" // IR(45058, 13)
  "IAddSatINTEL\0" // IR(45071, 13)
  "UAddSatINTEL\0" // IR(45084, 13)
  "IAverageINTEL\0" // IR(45097, 14)
  "UAverageINTEL\0" // IR(45111, 14)
  "IAverageRoundedINTEL\0" // IR(45125, 21)
  "UAverageRoundedINTEL\0" // IR(45146, 21)
  "ISubSatINTEL\0" // IR(45167, 13)
  "USubSatINTEL\0" // IR(45180, 13)
  "IMul32x16INTEL\0" // IR(45193, 15)
  "UMul32x16INTEL\0" // IR(45208, 15)
  "ConstantFunctionPointerINTEL\0" // IR(45223, 29)
  "FunctionPointerCallINTEL\0" // IR(45252, 25)
  "AsmTargetINTEL\0" // IR(45277, 15)
  "AsmCallINTEL\0" // IR(45292, 13)
  "AtomicFMinEXT\0" // IR(45305, 14)
  "AtomicFMaxEXT\0" // IR(45319, 14)
  "AssumeTrueKHR\0" // IR(45333, 14)
  "ExpectKHR\0" // IR(45347, 10)
  "DecorateString\0" // IR(45357, 15)
  "DecorateStringGOOGLE\0" // IR(45372, 21)
  "MemberDecorateString\0" // IR(45393, 21)
  "MemberDecorateStringGOOGLE\0" // IR(45414, 27)
  "VmeImageINTEL\0" // IR(45441, 14)
  "TypeVmeImageINTEL\0" // IR(45455, 18)
  "TypeAvcImePayloadINTEL\0" // IR(45473, 23)
  "TypeAvcRefPayloadINTEL\0" // IR(45496, 23)
  "TypeAvcSicPayloadINTEL\0" // IR(45519, 23)
  "TypeAvcMcePayloadINTEL\0" // IR(45542, 23)
  "TypeAvcMceResultINTEL\0" // IR(45565, 22)
  "TypeAvcImeResultINTEL\0" // IR(45587, 22)
  "TypeAvcImeResultSingleReferenceStreamoutINTEL\0" // IR(45609, 46)
  "TypeAvcImeResultDualReferenceStreamoutINTEL\0" // IR(45655, 44)
  "TypeAvcImeSingleReferenceStreaminINTEL\0" // IR(45699, 39)
  "TypeAvcImeDualReferenceStreaminINTEL\0" // IR(45738, 37)
  "TypeAvcRefResultINTEL\0" // IR(45775, 22)
  "TypeAvcSicResultINTEL\0" // IR(45797, 22)
  "SubgroupAvcMceGetDefaultInterBaseMultiReferencePenaltyINTEL\0" // IR(45819, 60)
  "SubgroupAvcMceSetInterBaseMultiReferencePenaltyINTEL\0" // IR(45879, 53)
  "SubgroupAvcMceGetDefaultInterShapePenaltyINTEL\0" // IR(45932, 47)
  "SubgroupAvcMceSetInterShapePenaltyINTEL\0" // IR(45979, 40)
  "SubgroupAvcMceGetDefaultInterDirectionPenaltyINTEL\0" // IR(46019, 51)
  "SubgroupAvcMceSetInterDirectionPenaltyINTEL\0" // IR(46070, 44)
  "SubgroupAvcMceGetDefaultIntraLumaShapePenaltyINTEL\0" // IR(46114, 51)
  "SubgroupAvcMceGetDefaultInterMotionVectorCostTableINTEL\0" // IR(46165, 56)
  "SubgroupAvcMceGetDefaultHighPenaltyCostTableINTEL\0" // IR(46221, 50)
  "SubgroupAvcMceGetDefaultMediumPenaltyCostTableINTEL\0" // IR(46271, 52)
  "SubgroupAvcMceGetDefaultLowPenaltyCostTableINTEL\0" // IR(46323, 49)
  "SubgroupAvcMceSetMotionVectorCostFunctionINTEL\0" // IR(46372, 47)
  "SubgroupAvcMceGetDefaultIntraLumaModePenaltyINTEL\0" // IR(46419, 50)
  "SubgroupAvcMceGetDefaultNonDcLumaIntraPenaltyINTEL\0" // IR(46469, 51)
  "SubgroupAvcMceGetDefaultIntraChromaModeBasePenaltyINTEL\0" // IR(46520, 56)
  "SubgroupAvcMceSetAcOnlyHaarINTEL\0" // IR(46576, 33)
  "SubgroupAvcMceSetSourceInterlacedFieldPolarityINTEL\0" // IR(46609, 52)
  "SubgroupAvcMceSetSingleReferenceInterlacedFieldPolarityINTEL\0" // IR(46661, 61)
  "SubgroupAvcMceSetDualReferenceInterlacedFieldPolaritiesINTEL\0" // IR(46722, 61)
  "SubgroupAvcMceConvertToImePayloadINTEL\0" // IR(46783, 39)
  "SubgroupAvcMceConvertToImeResultINTEL\0" // IR(46822, 38)
  "SubgroupAvcMceConvertToRefPayloadINTEL\0" // IR(46860, 39)
  "SubgroupAvcMceConvertToRefResultINTEL\0" // IR(46899, 38)
  "SubgroupAvcMceConvertToSicPayloadINTEL\0" // IR(46937, 39)
  "SubgroupAvcMceConvertToSicResultINTEL\0" // IR(46976, 38)
  "SubgroupAvcMceGetMotionVectorsINTEL\0" // IR(47014, 36)
  "SubgroupAvcMceGetInterDistortionsINTEL\0" // IR(47050, 39)
  "SubgroupAvcMceGetBestInterDistortionsINTEL\0" // IR(47089, 43)
  "SubgroupAvcMceGetInterMajorShapeINTEL\0" // IR(47132, 38)
  "SubgroupAvcMceGetInterMinorShapeINTEL\0" // IR(47170, 38)
  "SubgroupAvcMceGetInterDirectionsINTEL\0" // IR(47208, 38)
  "SubgroupAvcMceGetInterMotionVectorCountINTEL\0" // IR(47246, 45)
  "SubgroupAvcMceGetInterReferenceIdsINTEL\0" // IR(47291, 40)
  "SubgroupAvcMceGetInterReferenceInterlacedFieldPolaritiesINTEL\0" // IR(47331, 62)
  "SubgroupAvcImeInitializeINTEL\0" // IR(47393, 30)
  "SubgroupAvcImeSetSingleReferenceINTEL\0" // IR(47423, 38)
  "SubgroupAvcImeSetDualReferenceINTEL\0" // IR(47461, 36)
  "SubgroupAvcImeRefWindowSizeINTEL\0" // IR(47497, 33)
  "SubgroupAvcImeAdjustRefOffsetINTEL\0" // IR(47530, 35)
  "SubgroupAvcImeConvertToMcePayloadINTEL\0" // IR(47565, 39)
  "SubgroupAvcImeSetMaxMotionVectorCountINTEL\0" // IR(47604, 43)
  "SubgroupAvcImeSetUnidirectionalMixDisableINTEL\0" // IR(47647, 47)
  "SubgroupAvcImeSetEarlySearchTerminationThresholdINTEL\0" // IR(47694, 54)
  "SubgroupAvcImeSetWeightedSadINTEL\0" // IR(47748, 34)
  "SubgroupAvcImeEvaluateWithSingleReferenceINTEL\0" // IR(47782, 47)
  "SubgroupAvcImeEvaluateWithDualReferenceINTEL\0" // IR(47829, 45)
  "SubgroupAvcImeEvaluateWithSingleReferenceStreaminINTEL\0" // IR(47874, 55)
  "SubgroupAvcImeEvaluateWithDualReferenceStreaminINTEL\0" // IR(47929, 53)
  "SubgroupAvcImeEvaluateWithSingleReferenceStreamoutINTEL\0" // IR(47982, 56)
  "SubgroupAvcImeEvaluateWithDualReferenceStreamoutINTEL\0" // IR(48038, 54)
  "SubgroupAvcImeEvaluateWithSingleReferenceStreaminoutINTEL\0" // IR(48092, 58)
  "SubgroupAvcImeEvaluateWithDualReferenceStreaminoutINTEL\0" // IR(48150, 56)
  "SubgroupAvcImeConvertToMceResultINTEL\0" // IR(48206, 38)
  "SubgroupAvcImeGetSingleReferenceStreaminINTEL\0" // IR(48244, 46)
  "SubgroupAvcImeGetDualReferenceStreaminINTEL\0" // IR(48290, 44)
  "SubgroupAvcImeStripSingleReferenceStreamoutINTEL\0" // IR(48334, 49)
  "SubgroupAvcImeStripDualReferenceStreamoutINTEL\0" // IR(48383, 47)
  "SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeMotionVectorsINTEL\0" // IR(48430, 70)
  "SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeDistortionsINTEL\0" // IR(48500, 68)
  "SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeReferenceIdsINTEL\0" // IR(48568, 69)
  "SubgroupAvcImeGetStreamoutDualReferenceMajorShapeMotionVectorsINTEL\0" // IR(48637, 68)
  "SubgroupAvcImeGetStreamoutDualReferenceMajorShapeDistortionsINTEL\0" // IR(48705, 66)
  "SubgroupAvcImeGetStreamoutDualReferenceMajorShapeReferenceIdsINTEL\0" // IR(48771, 67)
  "SubgroupAvcImeGetBorderReachedINTEL\0" // IR(48838, 36)
  "SubgroupAvcImeGetTruncatedSearchIndicationINTEL\0" // IR(48874, 48)
  "SubgroupAvcImeGetUnidirectionalEarlySearchTerminationINTEL\0" // IR(48922, 59)
  "SubgroupAvcImeGetWeightingPatternMinimumMotionVectorINTEL\0" // IR(48981, 58)
  "SubgroupAvcImeGetWeightingPatternMinimumDistortionINTEL\0" // IR(49039, 56)
  "SubgroupAvcFmeInitializeINTEL\0" // IR(49095, 30)
  "SubgroupAvcBmeInitializeINTEL\0" // IR(49125, 30)
  "SubgroupAvcRefConvertToMcePayloadINTEL\0" // IR(49155, 39)
  "SubgroupAvcRefSetBidirectionalMixDisableINTEL\0" // IR(49194, 46)
  "SubgroupAvcRefSetBilinearFilterEnableINTEL\0" // IR(49240, 43)
  "SubgroupAvcRefEvaluateWithSingleReferenceINTEL\0" // IR(49283, 47)
  "SubgroupAvcRefEvaluateWithDualReferenceINTEL\0" // IR(49330, 45)
  "SubgroupAvcRefEvaluateWithMultiReferenceINTEL\0" // IR(49375, 46)
  "SubgroupAvcRefEvaluateWithMultiReferenceInterlacedINTEL\0" // IR(49421, 56)
  "SubgroupAvcRefConvertToMceResultINTEL\0" // IR(49477, 38)
  "SubgroupAvcSicInitializeINTEL\0" // IR(49515, 30)
  "SubgroupAvcSicConfigureSkcINTEL\0" // IR(49545, 32)
  "SubgroupAvcSicConfigureIpeLumaINTEL\0" // IR(49577, 36)
  "SubgroupAvcSicConfigureIpeLumaChromaINTEL\0" // IR(49613, 42)
  "SubgroupAvcSicGetMotionVectorMaskINTEL\0" // IR(49655, 39)
  "SubgroupAvcSicConvertToMcePayloadINTEL\0" // IR(49694, 39)
  "SubgroupAvcSicSetIntraLumaShapePenaltyINTEL\0" // IR(49733, 44)
  "SubgroupAvcSicSetIntraLumaModeCostFunctionINTEL\0" // IR(49777, 48)
  "SubgroupAvcSicSetIntraChromaModeCostFunctionINTEL\0" // IR(49825, 50)
  "SubgroupAvcSicSetBilinearFilterEnableINTEL\0" // IR(49875, 43)
  "SubgroupAvcSicSetSkcForwardTransformEnableINTEL\0" // IR(49918, 48)
  "SubgroupAvcSicSetBlockBasedRawSkipSadINTEL\0" // IR(49966, 43)
  "SubgroupAvcSicEvaluateIpeINTEL\0" // IR(50009, 31)
  "SubgroupAvcSicEvaluateWithSingleReferenceINTEL\0" // IR(50040, 47)
  "SubgroupAvcSicEvaluateWithDualReferenceINTEL\0" // IR(50087, 45)
  "SubgroupAvcSicEvaluateWithMultiReferenceINTEL\0" // IR(50132, 46)
  "SubgroupAvcSicEvaluateWithMultiReferenceInterlacedINTEL\0" // IR(50178, 56)
  "SubgroupAvcSicConvertToMceResultINTEL\0" // IR(50234, 38)
  "SubgroupAvcSicGetIpeLumaShapeINTEL\0" // IR(50272, 35)
  "SubgroupAvcSicGetBestIpeLumaDistortionINTEL\0" // IR(50307, 44)
  "SubgroupAvcSicGetBestIpeChromaDistortionINTEL\0" // IR(50351, 46)
  "SubgroupAvcSicGetPackedIpeLumaModesINTEL\0" // IR(50397, 41)
  "SubgroupAvcSicGetIpeChromaModeINTEL\0" // IR(50438, 36)
  "SubgroupAvcSicGetPackedSkcLumaCountThresholdINTEL\0" // IR(50474, 50)
  "SubgroupAvcSicGetPackedSkcLumaSumThresholdINTEL\0" // IR(50524, 48)
  "SubgroupAvcSicGetInterRawSadsINTEL\0" // IR(50572, 35)
  "SaveMemoryINTEL\0" // IR(50607, 16)
  "RestoreMemoryINTEL\0" // IR(50623, 19)
  "ArbitraryFloatSinCosPiALTERA\0" // IR(50642, 29)
  "ArbitraryFloatSinCosPiINTEL\0" // IR(50671, 28)
  "ArbitraryFloatCastALTERA\0" // IR(50699, 25)
  "ArbitraryFloatCastINTEL\0" // IR(50724, 24)
  "ArbitraryFloatCastFromIntALTERA\0" // IR(50748, 32)
  "ArbitraryFloatCastFromIntINTEL\0" // IR(50780, 31)
  "ArbitraryFloatCastToIntALTERA\0" // IR(50811, 30)
  "ArbitraryFloatCastToIntINTEL\0" // IR(50841, 29)
  "ArbitraryFloatAddALTERA\0" // IR(50870, 24)
  "ArbitraryFloatAddINTEL\0" // IR(50894, 23)
  "ArbitraryFloatSubALTERA\0" // IR(50917, 24)
  "ArbitraryFloatSubINTEL\0" // IR(50941, 23)
  "ArbitraryFloatMulALTERA\0" // IR(50964, 24)
  "ArbitraryFloatMulINTEL\0" // IR(50988, 23)
  "ArbitraryFloatDivALTERA\0" // IR(51011, 24)
  "ArbitraryFloatDivINTEL\0" // IR(51035, 23)
  "ArbitraryFloatGTALTERA\0" // IR(51058, 23)
  "ArbitraryFloatGTINTEL\0" // IR(51081, 22)
  "ArbitraryFloatGEALTERA\0" // IR(51103, 23)
  "ArbitraryFloatGEINTEL\0" // IR(51126, 22)
  "ArbitraryFloatLTALTERA\0" // IR(51148, 23)
  "ArbitraryFloatLTINTEL\0" // IR(51171, 22)
  "ArbitraryFloatLEALTERA\0" // IR(51193, 23)
  "ArbitraryFloatLEINTEL\0" // IR(51216, 22)
  "ArbitraryFloatEQALTERA\0" // IR(51238, 23)
  "ArbitraryFloatEQINTEL\0" // IR(51261, 22)
  "ArbitraryFloatRecipALTERA\0" // IR(51283, 26)
  "ArbitraryFloatRecipINTEL\0" // IR(51309, 25)
  "ArbitraryFloatRSqrtALTERA\0" // IR(51334, 26)
  "ArbitraryFloatRSqrtINTEL\0" // IR(51360, 25)
  "ArbitraryFloatCbrtALTERA\0" // IR(51385, 25)
  "ArbitraryFloatCbrtINTEL\0" // IR(51410, 24)
  "ArbitraryFloatHypotALTERA\0" // IR(51434, 26)
  "ArbitraryFloatHypotINTEL\0" // IR(51460, 25)
  "ArbitraryFloatSqrtALTERA\0" // IR(51485, 25)
  "ArbitraryFloatSqrtINTEL\0" // IR(51510, 24)
  "ArbitraryFloatLogINTEL\0" // IR(51534, 23)
  "ArbitraryFloatLog2INTEL\0" // IR(51557, 24)
  "ArbitraryFloatLog10INTEL\0" // IR(51581, 25)
  "ArbitraryFloatLog1pINTEL\0" // IR(51606, 25)
  "ArbitraryFloatExpINTEL\0" // IR(51631, 23)
  "ArbitraryFloatExp2INTEL\0" // IR(51654, 24)
  "ArbitraryFloatExp10INTEL\0" // IR(51678, 25)
  "ArbitraryFloatExpm1INTEL\0" // IR(51703, 25)
  "ArbitraryFloatSinINTEL\0" // IR(51728, 23)
  "ArbitraryFloatCosINTEL\0" // IR(51751, 23)
  "ArbitraryFloatSinCosINTEL\0" // IR(51774, 26)
  "ArbitraryFloatSinPiINTEL\0" // IR(51800, 25)
  "ArbitraryFloatCosPiINTEL\0" // IR(51825, 25)
  "ArbitraryFloatASinINTEL\0" // IR(51850, 24)
  "ArbitraryFloatASinPiINTEL\0" // IR(51874, 26)
  "ArbitraryFloatACosINTEL\0" // IR(51900, 24)
  "ArbitraryFloatACosPiINTEL\0" // IR(51924, 26)
  "ArbitraryFloatATanINTEL\0" // IR(51950, 24)
  "ArbitraryFloatATanPiINTEL\0" // IR(51974, 26)
  "ArbitraryFloatATan2INTEL\0" // IR(52000, 25)
  "ArbitraryFloatPowINTEL\0" // IR(52025, 23)
  "ArbitraryFloatPowRINTEL\0" // IR(52048, 24)
  "ArbitraryFloatPowNINTEL\0" // IR(52072, 24)
  "LoopControlINTEL\0" // IR(52096, 17)
  "AliasDomainDeclINTEL\0" // IR(52113, 21)
  "AliasScopeDeclINTEL\0" // IR(52134, 20)
  "AliasScopeListDeclINTEL\0" // IR(52154, 24)
  "FixedSqrtALTERA\0" // IR(52178, 16)
  "FixedSqrtINTEL\0" // IR(52194, 15)
  "FixedRecipALTERA\0" // IR(52209, 17)
  "FixedRecipINTEL\0" // IR(52226, 16)
  "FixedRsqrtALTERA\0" // IR(52242, 17)
  "FixedRsqrtINTEL\0" // IR(52259, 16)
  "FixedSinALTERA\0" // IR(52275, 15)
  "FixedSinINTEL\0" // IR(52290, 14)
  "FixedCosALTERA\0" // IR(52304, 15)
  "FixedCosINTEL\0" // IR(52319, 14)
  "FixedSinCosALTERA\0" // IR(52333, 18)
  "FixedSinCosINTEL\0" // IR(52351, 17)
  "FixedSinPiALTERA\0" // IR(52368, 17)
  "FixedSinPiINTEL\0" // IR(52385, 16)
  "FixedCosPiALTERA\0" // IR(52401, 17)
  "FixedCosPiINTEL\0" // IR(52418, 16)
  "FixedSinCosPiALTERA\0" // IR(52434, 20)
  "FixedSinCosPiINTEL\0" // IR(52454, 19)
  "FixedLogALTERA\0" // IR(52473, 15)
  "FixedLogINTEL\0" // IR(52488, 14)
  "FixedExpALTERA\0" // IR(52502, 15)
  "FixedExpINTEL\0" // IR(52517, 14)
  "PtrCastToCrossWorkgroupALTERA\0" // IR(52531, 30)
  "PtrCastToCrossWorkgroupINTEL\0" // IR(52561, 29)
  "CrossWorkgroupCastToPtrALTERA\0" // IR(52590, 30)
  "CrossWorkgroupCastToPtrINTEL\0" // IR(52620, 29)
  "ReadPipeBlockingALTERA\0" // IR(52649, 23)
  "ReadPipeBlockingINTEL\0" // IR(52672, 22)
  "WritePipeBlockingALTERA\0" // IR(52694, 24)
  "WritePipeBlockingINTEL\0" // IR(52718, 23)
  "RayQueryGetRayTMinKHR\0" // IR(52741, 22)
  "RayQueryGetRayFlagsKHR\0" // IR(52763, 23)
  "RayQueryGetIntersectionTKHR\0" // IR(52786, 28)
  "RayQueryGetIntersectionInstanceCustomIndexKHR\0" // IR(52814, 46)
  "RayQueryGetIntersectionInstanceIdKHR\0" // IR(52860, 37)
  "RayQueryGetIntersectionInstanceShaderBindingTableRecordOffsetKHR\0" // IR(52897, 65)
  "RayQueryGetIntersectionGeometryIndexKHR\0" // IR(52962, 40)
  "RayQueryGetIntersectionPrimitiveIndexKHR\0" // IR(53002, 41)
  "RayQueryGetIntersectionBarycentricsKHR\0" // IR(53043, 39)
  "RayQueryGetIntersectionFrontFaceKHR\0" // IR(53082, 36)
  "RayQueryGetIntersectionCandidateAABBOpaqueKHR\0" // IR(53118, 46)
  "RayQueryGetIntersectionObjectRayDirectionKHR\0" // IR(53164, 45)
  "RayQueryGetIntersectionObjectRayOriginKHR\0" // IR(53209, 42)
  "RayQueryGetWorldRayDirectionKHR\0" // IR(53251, 32)
  "RayQueryGetWorldRayOriginKHR\0" // IR(53283, 29)
  "RayQueryGetIntersectionObjectToWorldKHR\0" // IR(53312, 40)
  "RayQueryGetIntersectionWorldToObjectKHR\0" // IR(53352, 40)
  "AtomicFAddEXT\0" // IR(53392, 14)
  "TypeBufferSurfaceINTEL\0" // IR(53406, 23)
  "TypeStructContinuedINTEL\0" // IR(53429, 25)
  "ConstantCompositeContinuedINTEL\0" // IR(53454, 32)
  "SpecConstantCompositeContinuedINTEL\0" // IR(53486, 36)
  "CompositeConstructContinuedINTEL\0" // IR(53522, 33)
  "ConvertFToBF16INTEL\0" // IR(53555, 20)
  "ConvertBF16ToFINTEL\0" // IR(53575, 20)
  "ControlBarrierArriveEXT\0" // IR(53595, 24)
  "ControlBarrierArriveINTEL\0" // IR(53619, 26)
  "ControlBarrierWaitEXT\0" // IR(53645, 22)
  "ControlBarrierWaitINTEL\0" // IR(53667, 24)
  "TaskSequenceCreateALTERA\0" // IR(53691, 25)
  "TaskSequenceCreateINTEL\0" // IR(53716, 24)
  "TaskSequenceAsyncALTERA\0" // IR(53740, 24)
  "TaskSequenceAsyncINTEL\0" // IR(53764, 23)
  "TaskSequenceGetALTERA\0" // IR(53787, 22)
  "TaskSequenceGetINTEL\0" // IR(53809, 21)
  "TaskSequenceReleaseALTERA\0" // IR(53830, 26)
  "TaskSequenceReleaseINTEL\0" // IR(53856, 25)
  "TypeTaskSequenceALTERA\0" // IR(53881, 23)
  "TypeTaskSequenceINTEL\0" // IR(53904, 22)
  "StochasticRoundFToFINTEL\0" // IR(53926, 25)
  "ClampStochasticRoundFToSINTEL\0" // IR(53951, 30)
  "SubgroupBlockPrefetchINTEL\0" // IR(53981, 27)
  "Subgroup2DBlockLoadINTEL\0" // IR(54008, 25)
  "Subgroup2DBlockLoadTransformINTEL\0" // IR(54033, 34)
  "Subgroup2DBlockLoadTransposeINTEL\0" // IR(54067, 34)
  "Subgroup2DBlockPrefetchINTEL\0" // IR(54101, 29)
  "Subgroup2DBlockStoreINTEL\0" // IR(54130, 26)
  "SPV_OPERAND_TYPE_OPTIONAL_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS\0" // IR(54156, 62)
  "BitwiseFunctionINTEL\0" // IR(54218, 21)
  "ConditionalExtensionINTEL\0" // IR(54239, 26)
  "ConditionalEntryPointINTEL\0" // IR(54265, 27)
  "ConditionalCapabilityINTEL\0" // IR(54292, 27)
  "SpecConstantTargetINTEL\0" // IR(54319, 24)
  "SpecConstantArchitectureINTEL\0" // IR(54343, 30)
  "SPV_OPERAND_TYPE_VARIABLE_CAPABILITY\0" // IR(54373, 37)
  "SpecConstantCapabilitiesINTEL\0" // IR(54410, 30)
  "ConditionalCopyObjectINTEL\0" // IR(54440, 27)
  "PredicatedLoadINTEL\0" // IR(54467, 20)
  "PredicatedStoreINTEL\0" // IR(54487, 21)
  "GroupIMulKHR\0" // IR(54508, 13)
  "GroupFMulKHR\0" // IR(54521, 13)
  "GroupBitwiseAndKHR\0" // IR(54534, 19)
  "GroupBitwiseOrKHR\0" // IR(54553, 18)
  "GroupBitwiseXorKHR\0" // IR(54571, 19)
  "GroupLogicalAndKHR\0" // IR(54590, 19)
  "GroupLogicalOrKHR\0" // IR(54609, 18)
  "GroupLogicalXorKHR\0" // IR(54627, 19)
  "ClampConvertFToSINTEL\0" // IR(54646, 22)
  "RoundFToTF32INTEL\0" // IR(54668, 18)
  "MaskedGatherINTEL\0" // IR(54686, 18)
  "MaskedScatterINTEL\0" // IR(54704, 19)
  "ConvertHandleToImageINTEL\0" // IR(54723, 26)
  "ConvertHandleToSamplerINTEL\0" // IR(54749, 28)
  "ConvertHandleToSampledImageINTEL\0" // IR(54777, 33)
  "FDot2MixAcc32VALVE\0" // IR(54810, 19)
  "FDot2MixAcc16VALVE\0" // IR(54829, 19)
  "FDot4MixAcc32VALVE\0" // IR(54848, 19)
  "CALL\0" // IR(54867, 5)
  "MIN_SAD\0" // IR(54872, 8)
  "MIN_SAD_COST\0" // IR(54880, 13)
  "RAW_SAD\0" // IR(54893, 8)
  "DebugInfoNone\0" // IR(54901, 14)
  "DebugCompilationUnit\0" // IR(54915, 21)
  "SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING\0" // IR(54936, 52)
  "DebugTypeBasic\0" // IR(54988, 15)
  "SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS\0" // IR(55003, 34)
  "DebugTypePointer\0" // IR(55037, 17)
  "SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER\0" // IR(55054, 38)
  "DebugTypeQualifier\0" // IR(55092, 19)
  "DebugTypeArray\0" // IR(55111, 15)
  "DebugTypeVector\0" // IR(55126, 16)
  "DebugTypedef\0" // IR(55142, 13)
  "DebugTypeFunction\0" // IR(55155, 18)
  "DebugTypeEnum\0" // IR(55173, 14)
  "SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE\0" // IR(55187, 38)
  "DebugTypeComposite\0" // IR(55225, 19)
  "DebugTypeMember\0" // IR(55244, 16)
  "DebugTypeInheritance\0" // IR(55260, 21)
  "DebugTypePtrToMember\0" // IR(55281, 21)
  "DebugTypeTemplate\0" // IR(55302, 18)
  "DebugTypeTemplateParameter\0" // IR(55320, 27)
  "DebugTypeTemplateTemplateParameter\0" // IR(55347, 35)
  "DebugTypeTemplateParameterPack\0" // IR(55382, 31)
  "DebugGlobalVariable\0" // IR(55413, 20)
  "DebugFunctionDeclaration\0" // IR(55433, 25)
  "DebugFunction\0" // IR(55458, 14)
  "DebugLexicalBlock\0" // IR(55472, 18)
  "DebugLexicalBlockDiscriminator\0" // IR(55490, 31)
  "DebugScope\0" // IR(55521, 11)
  "DebugNoScope\0" // IR(55532, 13)
  "DebugInlinedAt\0" // IR(55545, 15)
  "SPV_OPERAND_TYPE_OPTIONAL_LITERAL_INTEGER\0" // IR(55560, 42)
  "DebugLocalVariable\0" // IR(55602, 19)
  "DebugInlinedVariable\0" // IR(55621, 21)
  "DebugDeclare\0" // IR(55642, 13)
  "DebugValue\0" // IR(55655, 11)
  "SPV_OPERAND_TYPE_DEBUG_OPERATION\0" // IR(55666, 33)
  "DebugOperation\0" // IR(55699, 15)
  "DebugExpression\0" // IR(55714, 16)
  "DebugMacroDef\0" // IR(55730, 14)
  "DebugMacroUndef\0" // IR(55744, 16)
  "Round\0" // IR(55760, 6)
  "RoundEven\0" // IR(55766, 10)
  "Trunc\0" // IR(55776, 6)
  "FAbs\0" // IR(55782, 5)
  "SAbs\0" // IR(55787, 5)
  "FSign\0" // IR(55792, 6)
  "SSign\0" // IR(55798, 6)
  "Floor\0" // IR(55804, 6)
  "Ceil\0" // IR(55810, 5)
  "Fract\0" // IR(55815, 6)
  "Radians\0" // IR(55821, 8)
  "Degrees\0" // IR(55829, 8)
  "Sin\0" // IR(55837, 4)
  "Cos\0" // IR(55841, 4)
  "Tan\0" // IR(55845, 4)
  "Asin\0" // IR(55849, 5)
  "Acos\0" // IR(55854, 5)
  "Atan\0" // IR(55859, 5)
  "Sinh\0" // IR(55864, 5)
  "Cosh\0" // IR(55869, 5)
  "Tanh\0" // IR(55874, 5)
  "Asinh\0" // IR(55879, 6)
  "Acosh\0" // IR(55885, 6)
  "Atanh\0" // IR(55891, 6)
  "Atan2\0" // IR(55897, 6)
  "Pow\0" // IR(55903, 4)
  "Exp\0" // IR(55907, 4)
  "Log\0" // IR(55911, 4)
  "Exp2\0" // IR(55915, 5)
  "Log2\0" // IR(55920, 5)
  "Sqrt\0" // IR(55925, 5)
  "InverseSqrt\0" // IR(55930, 12)
  "Determinant\0" // IR(55942, 12)
  "MatrixInverse\0" // IR(55954, 14)
  "Modf\0" // IR(55968, 5)
  "ModfStruct\0" // IR(55973, 11)
  "FMin\0" // IR(55984, 5)
  "UMin\0" // IR(55989, 5)
  "SMin\0" // IR(55994, 5)
  "FMax\0" // IR(55999, 5)
  "UMax\0" // IR(56004, 5)
  "SMax\0" // IR(56009, 5)
  "FClamp\0" // IR(56014, 7)
  "UClamp\0" // IR(56021, 7)
  "SClamp\0" // IR(56028, 7)
  "FMix\0" // IR(56035, 5)
  "IMix\0" // IR(56040, 5)
  "Step\0" // IR(56045, 5)
  "SmoothStep\0" // IR(56050, 11)
  "Fma\0" // IR(56061, 4)
  "Frexp\0" // IR(56065, 6)
  "FrexpStruct\0" // IR(56071, 12)
  "Ldexp\0" // IR(56083, 6)
  "PackSnorm4x8\0" // IR(56089, 13)
  "PackUnorm4x8\0" // IR(56102, 13)
  "PackSnorm2x16\0" // IR(56115, 14)
  "PackUnorm2x16\0" // IR(56129, 14)
  "PackHalf2x16\0" // IR(56143, 13)
  "PackDouble2x32\0" // IR(56156, 15)
  "UnpackSnorm2x16\0" // IR(56171, 16)
  "UnpackUnorm2x16\0" // IR(56187, 16)
  "UnpackHalf2x16\0" // IR(56203, 15)
  "UnpackSnorm4x8\0" // IR(56218, 15)
  "UnpackUnorm4x8\0" // IR(56233, 15)
  "UnpackDouble2x32\0" // IR(56248, 17)
  "Length\0" // IR(56265, 7)
  "Distance\0" // IR(56272, 9)
  "Cross\0" // IR(56281, 6)
  "Normalize\0" // IR(56287, 10)
  "FaceForward\0" // IR(56297, 12)
  "Reflect\0" // IR(56309, 8)
  "Refract\0" // IR(56317, 8)
  "FindILsb\0" // IR(56325, 9)
  "FindSMsb\0" // IR(56334, 9)
  "FindUMsb\0" // IR(56343, 9)
  "InterpolateAtCentroid\0" // IR(56352, 22)
  "InterpolateAtSample\0" // IR(56374, 20)
  "InterpolateAtOffset\0" // IR(56394, 20)
  "NMin\0" // IR(56414, 5)
  "NMax\0" // IR(56419, 5)
  "NClamp\0" // IR(56424, 7)
  "ArgumentInfo\0" // IR(56431, 13)
  "ArgumentStorageBuffer\0" // IR(56444, 22)
  "ArgumentUniform\0" // IR(56466, 16)
  "ArgumentPodStorageBuffer\0" // IR(56482, 25)
  "ArgumentPodUniform\0" // IR(56507, 19)
  "ArgumentPodPushConstant\0" // IR(56526, 24)
  "ArgumentSampledImage\0" // IR(56550, 21)
  "ArgumentStorageImage\0" // IR(56571, 21)
  "ArgumentSampler\0" // IR(56592, 16)
  "ArgumentWorkgroup\0" // IR(56608, 18)
  "SpecConstantWorkgroupSize\0" // IR(56626, 26)
  "SpecConstantGlobalOffset\0" // IR(56652, 25)
  "SpecConstantWorkDim\0" // IR(56677, 20)
  "PushConstantGlobalOffset\0" // IR(56697, 25)
  "PushConstantEnqueuedLocalSize\0" // IR(56722, 30)
  "PushConstantGlobalSize\0" // IR(56752, 23)
  "PushConstantRegionOffset\0" // IR(56775, 25)
  "PushConstantNumWorkgroups\0" // IR(56800, 26)
  "PushConstantRegionGroupOffset\0" // IR(56826, 30)
  "ConstantDataStorageBuffer\0" // IR(56856, 26)
  "ConstantDataUniform\0" // IR(56882, 20)
  "PropertyRequiredWorkgroupSize\0" // IR(56902, 30)
  "SpecConstantSubgroupMaxSize\0" // IR(56932, 28)
  "ArgumentPointerPushConstant\0" // IR(56960, 28)
  "ArgumentPointerUniform\0" // IR(56988, 23)
  "ProgramScopeVariablesStorageBuffer\0" // IR(57011, 35)
  "ProgramScopeVariablePointerRelocation\0" // IR(57046, 38)
  "ImageArgumentInfoChannelOrderPushConstant\0" // IR(57084, 42)
  "ImageArgumentInfoChannelDataTypePushConstant\0" // IR(57126, 45)
  "ImageArgumentInfoChannelOrderUniform\0" // IR(57171, 37)
  "ImageArgumentInfoChannelDataTypeUniform\0" // IR(57208, 40)
  "ArgumentStorageTexelBuffer\0" // IR(57248, 27)
  "ArgumentUniformTexelBuffer\0" // IR(57275, 27)
  "ConstantDataPointerPushConstant\0" // IR(57302, 32)
  "ProgramScopeVariablePointerPushConstant\0" // IR(57334, 40)
  "PrintfInfo\0" // IR(57374, 11)
  "PrintfBufferStorageBuffer\0" // IR(57385, 26)
  "PrintfBufferPointerPushConstant\0" // IR(57411, 32)
  "NormalizedSamplerMaskPushConstant\0" // IR(57443, 34)
  "WorkgroupVariableSize\0" // IR(57477, 22)
  "DebugPrintf\0" // IR(57499, 12)
  "DebugGraph\0" // IR(57511, 11)
  "DebugTensor\0" // IR(57522, 12)
  "DebugImportedEntity\0" // IR(57534, 20)
  "DebugSource\0" // IR(57554, 12)
  "DebugFunctionDefinition\0" // IR(57566, 24)
  "DebugSourceContinued\0" // IR(57590, 21)
  "DebugLine\0" // IR(57611, 10)
  "DebugNoLine\0" // IR(57621, 12)
  "DebugBuildIdentifier\0" // IR(57633, 21)
  "DebugStoragePath\0" // IR(57654, 17)
  "DebugEntryPoint\0" // IR(57671, 16)
  "DebugTypeMatrix\0" // IR(57687, 16)
  "DebugTypeVectorIdEXT\0" // IR(57703, 21)
  "DebugTypeCooperativeMatrixKHR\0" // IR(57724, 30)
  "Configuration\0" // IR(57754, 14)
  "StartCounter\0" // IR(57768, 13)
  "StopCounter\0" // IR(57781, 12)
  "PushConstants\0" // IR(57793, 14)
  "SpecializationMapEntry\0" // IR(57807, 23)
  "DescriptorSetBuffer\0" // IR(57830, 20)
  "DescriptorSetImage\0" // IR(57850, 19)
  "DescriptorSetSampler\0" // IR(57869, 21)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING\0" // IR(57890, 63)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS\0" // IR(57953, 45)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER\0" // IR(57998, 49)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE\0" // IR(58047, 49)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION\0" // IR(58096, 44)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY\0" // IR(58140, 50)
  "DebugModuleINTEL\0" // IR(58190, 17)
  "acos\0" // IR(58207, 5)
  "acosh\0" // IR(58212, 6)
  "acospi\0" // IR(58218, 7)
  "asin\0" // IR(58225, 5)
  "asinh\0" // IR(58230, 6)
  "asinpi\0" // IR(58236, 7)
  "atan\0" // IR(58243, 5)
  "atan2\0" // IR(58248, 6)
  "atanh\0" // IR(58254, 6)
  "atanpi\0" // IR(58260, 7)
  "atan2pi\0" // IR(58267, 8)
  "cbrt\0" // IR(58275, 5)
  "ceil\0" // IR(58280, 5)
  "copysign\0" // IR(58285, 9)
  "cos\0" // IR(58294, 4)
  "cosh\0" // IR(58298, 5)
  "cospi\0" // IR(58303, 6)
  "erfc\0" // IR(58309, 5)
  "erf\0" // IR(58314, 4)
  "exp\0" // IR(58318, 4)
  "exp2\0" // IR(58322, 5)
  "exp10\0" // IR(58327, 6)
  "expm1\0" // IR(58333, 6)
  "fabs\0" // IR(58339, 5)
  "fdim\0" // IR(58344, 5)
  "floor\0" // IR(58349, 6)
  "fma\0" // IR(58355, 4)
  "fmax\0" // IR(58359, 5)
  "fmin\0" // IR(58364, 5)
  "fmod\0" // IR(58369, 5)
  "fract\0" // IR(58374, 6)
  "frexp\0" // IR(58380, 6)
  "hypot\0" // IR(58386, 6)
  "ilogb\0" // IR(58392, 6)
  "ldexp\0" // IR(58398, 6)
  "lgamma\0" // IR(58404, 7)
  "lgamma_r\0" // IR(58411, 9)
  "log\0" // IR(58420, 4)
  "log2\0" // IR(58424, 5)
  "log10\0" // IR(58429, 6)
  "log1p\0" // IR(58435, 6)
  "logb\0" // IR(58441, 5)
  "mad\0" // IR(58446, 4)
  "maxmag\0" // IR(58450, 7)
  "minmag\0" // IR(58457, 7)
  "modf\0" // IR(58464, 5)
  "nan\0" // IR(58469, 4)
  "nextafter\0" // IR(58473, 10)
  "pow\0" // IR(58483, 4)
  "pown\0" // IR(58487, 5)
  "powr\0" // IR(58492, 5)
  "remainder\0" // IR(58497, 10)
  "remquo\0" // IR(58507, 7)
  "rint\0" // IR(58514, 5)
  "rootn\0" // IR(58519, 6)
  "round\0" // IR(58525, 6)
  "rsqrt\0" // IR(58531, 6)
  "sin\0" // IR(58537, 4)
  "sincos\0" // IR(58541, 7)
  "sinh\0" // IR(58548, 5)
  "sinpi\0" // IR(58553, 6)
  "sqrt\0" // IR(58559, 5)
  "tan\0" // IR(58564, 4)
  "tanh\0" // IR(58568, 5)
  "tanpi\0" // IR(58573, 6)
  "tgamma\0" // IR(58579, 7)
  "trunc\0" // IR(58586, 6)
  "half_cos\0" // IR(58592, 9)
  "half_divide\0" // IR(58601, 12)
  "half_exp\0" // IR(58613, 9)
  "half_exp2\0" // IR(58622, 10)
  "half_exp10\0" // IR(58632, 11)
  "half_log\0" // IR(58643, 9)
  "half_log2\0" // IR(58652, 10)
  "half_log10\0" // IR(58662, 11)
  "half_powr\0" // IR(58673, 10)
  "half_recip\0" // IR(58683, 11)
  "half_rsqrt\0" // IR(58694, 11)
  "half_sin\0" // IR(58705, 9)
  "half_sqrt\0" // IR(58714, 10)
  "half_tan\0" // IR(58724, 9)
  "native_cos\0" // IR(58733, 11)
  "native_divide\0" // IR(58744, 14)
  "native_exp\0" // IR(58758, 11)
  "native_exp2\0" // IR(58769, 12)
  "native_exp10\0" // IR(58781, 13)
  "native_log\0" // IR(58794, 11)
  "native_log2\0" // IR(58805, 12)
  "native_log10\0" // IR(58817, 13)
  "native_powr\0" // IR(58830, 12)
  "native_recip\0" // IR(58842, 13)
  "native_rsqrt\0" // IR(58855, 13)
  "native_sin\0" // IR(58868, 11)
  "native_sqrt\0" // IR(58879, 12)
  "native_tan\0" // IR(58891, 11)
  "fclamp\0" // IR(58902, 7)
  "degrees\0" // IR(58909, 8)
  "fmax_common\0" // IR(58917, 12)
  "fmin_common\0" // IR(58929, 12)
  "mix\0" // IR(58941, 4)
  "radians\0" // IR(58945, 8)
  "step\0" // IR(58953, 5)
  "smoothstep\0" // IR(58958, 11)
  "sign\0" // IR(58969, 5)
  "cross\0" // IR(58974, 6)
  "distance\0" // IR(58980, 9)
  "length\0" // IR(58989, 7)
  "normalize\0" // IR(58996, 10)
  "fast_distance\0" // IR(59006, 14)
  "fast_length\0" // IR(59020, 12)
  "fast_normalize\0" // IR(59032, 15)
  "s_abs\0" // IR(59047, 6)
  "s_abs_diff\0" // IR(59053, 11)
  "s_add_sat\0" // IR(59064, 10)
  "u_add_sat\0" // IR(59074, 10)
  "s_hadd\0" // IR(59084, 7)
  "u_hadd\0" // IR(59091, 7)
  "s_rhadd\0" // IR(59098, 8)
  "u_rhadd\0" // IR(59106, 8)
  "s_clamp\0" // IR(59114, 8)
  "u_clamp\0" // IR(59122, 8)
  "clz\0" // IR(59130, 4)
  "ctz\0" // IR(59134, 4)
  "s_mad_hi\0" // IR(59138, 9)
  "u_mad_sat\0" // IR(59147, 10)
  "s_mad_sat\0" // IR(59157, 10)
  "s_max\0" // IR(59167, 6)
  "u_max\0" // IR(59173, 6)
  "s_min\0" // IR(59179, 6)
  "u_min\0" // IR(59185, 6)
  "s_mul_hi\0" // IR(59191, 9)
  "rotate\0" // IR(59200, 7)
  "s_sub_sat\0" // IR(59207, 10)
  "u_sub_sat\0" // IR(59217, 10)
  "u_upsample\0" // IR(59227, 11)
  "s_upsample\0" // IR(59238, 11)
  "popcount\0" // IR(59249, 9)
  "s_mad24\0" // IR(59258, 8)
  "u_mad24\0" // IR(59266, 8)
  "s_mul24\0" // IR(59274, 8)
  "u_mul24\0" // IR(59282, 8)
  "vloadn\0" // IR(59290, 7)
  "vstoren\0" // IR(59297, 8)
  "vload_half\0" // IR(59305, 11)
  "vload_halfn\0" // IR(59316, 12)
  "vstore_half\0" // IR(59328, 12)
  "vstore_half_r\0" // IR(59340, 14)
  "vstore_halfn\0" // IR(59354, 13)
  "vstore_halfn_r\0" // IR(59367, 15)
  "vloada_halfn\0" // IR(59382, 13)
  "vstorea_halfn\0" // IR(59395, 14)
  "vstorea_halfn_r\0" // IR(59409, 16)
  "shuffle\0" // IR(59425, 8)
  "shuffle2\0" // IR(59433, 9)
  "printf\0" // IR(59442, 7)
  "prefetch\0" // IR(59449, 9)
  "bitselect\0" // IR(59458, 10)
  "select\0" // IR(59468, 7)
  "u_abs\0" // IR(59475, 6)
  "u_abs_diff\0" // IR(59481, 11)
  "u_mul_hi\0" // IR(59492, 9)
  "u_mad_hi\0" // IR(59501, 9)
  "CubeFaceIndexAMD\0" // IR(59510, 17)
  "CubeFaceCoordAMD\0" // IR(59527, 17)
  "TimeAMD\0" // IR(59544, 8)
  "SwizzleInvocationsAMD\0" // IR(59552, 22)
  "SwizzleInvocationsMaskedAMD\0" // IR(59574, 28)
  "WriteInvocationAMD\0" // IR(59602, 19)
  "MbcntAMD\0" // IR(59621, 9)
  "InterpolateAtVertexAMD\0" // IR(59630, 23)
  "FMin3AMD\0" // IR(59653, 9)
  "UMin3AMD\0" // IR(59662, 9)
  "SMin3AMD\0" // IR(59671, 9)
  "FMax3AMD\0" // IR(59680, 9)
  "UMax3AMD\0" // IR(59689, 9)
  "SMax3AMD\0" // IR(59698, 9)
  "FMid3AMD\0" // IR(59707, 9)
  "UMid3AMD\0" // IR(59716, 9)
  "SMid3AMD\0" // IR(59725, 9)
  "ARGMAX\0" // IR(59734, 7)
  "AVG_POOL2D\0" // IR(59741, 11)
  "CONV2D\0" // IR(59752, 7)
  "CONV3D\0" // IR(59759, 7)
  "DEPTHWISE_CONV2D\0" // IR(59766, 17)
  "FFT2D\0" // IR(59783, 6)
  "MATMUL\0" // IR(59789, 7)
  "MAX_POOL2D\0" // IR(59796, 11)
  "RFFT2D\0" // IR(59807, 7)
  "TRANSPOSE_CONV2D\0" // IR(59814, 17)
  "CLAMP\0" // IR(59831, 6)
  "ERF\0" // IR(59837, 4)
  "SIGMOID\0" // IR(59841, 8)
  "TANH\0" // IR(59849, 5)
  "ADD\0" // IR(59854, 4)
  "ARITHMETIC_RIGHT_SHIFT\0" // IR(59858, 23)
  "BITWISE_AND\0" // IR(59881, 12)
  "BITWISE_OR\0" // IR(59893, 11)
  "BITWISE_XOR\0" // IR(59904, 12)
  "INTDIV\0" // IR(59916, 7)
  "LOGICAL_AND\0" // IR(59923, 12)
  "LOGICAL_LEFT_SHIFT\0" // IR(59935, 19)
  "LOGICAL_RIGHT_SHIFT\0" // IR(59954, 20)
  "LOGICAL_OR\0" // IR(59974, 11)
  "LOGICAL_XOR\0" // IR(59985, 12)
  "MAXIMUM\0" // IR(59997, 8)
  "MINIMUM\0" // IR(60005, 8)
  "MUL\0" // IR(60013, 4)
  "POW\0" // IR(60017, 4)
  "SUB\0" // IR(60021, 4)
  "TABLE\0" // IR(60025, 6)
  "ABS\0" // IR(60031, 4)
  "BITWISE_NOT\0" // IR(60035, 12)
  "CEIL\0" // IR(60047, 5)
  "CLZ\0" // IR(60052, 4)
  "COS\0" // IR(60056, 4)
  "EXP\0" // IR(60060, 4)
  "FLOOR\0" // IR(60064, 6)
  "LOG\0" // IR(60070, 4)
  "LOGICAL_NOT\0" // IR(60074, 12)
  "NEGATE\0" // IR(60086, 7)
  "RECIPROCAL\0" // IR(60093, 11)
  "RSQRT\0" // IR(60104, 6)
  "SIN\0" // IR(60110, 4)
  "SELECT\0" // IR(60114, 7)
  "EQUAL\0" // IR(60121, 6)
  "GREATER\0" // IR(60127, 8)
  "GREATER_EQUAL\0" // IR(60135, 14)
  "REDUCE_ALL\0" // IR(60149, 11)
  "REDUCE_ANY\0" // IR(60160, 11)
  "REDUCE_MAX\0" // IR(60171, 11)
  "REDUCE_MIN\0" // IR(60182, 11)
  "REDUCE_PRODUCT\0" // IR(60193, 15)
  "REDUCE_SUM\0" // IR(60208, 11)
  "CONCAT\0" // IR(60219, 7)
  "PAD\0" // IR(60226, 4)
  "RESHAPE\0" // IR(60230, 8)
  "REVERSE\0" // IR(60238, 8)
  "SLICE\0" // IR(60246, 6)
  "TILE\0" // IR(60252, 5)
  "TRANSPOSE\0" // IR(60257, 10)
  "GATHER\0" // IR(60267, 7)
  "SCATTER\0" // IR(60274, 8)
  "RESIZE\0" // IR(60282, 7)
  "CAST\0" // IR(60289, 5)
  "RESCALE\0" // IR(60294, 8)
;

// Array of IndexRanges, where each represents a string by referencing
// the kStrings table.
// This array contains all sequences of alias strings used in the grammar.
// This table is referenced by an IndexRange elsewhere, i.e. by the 'aliases'
// field of an instruction or operand description.
static const IndexRange kAliasSpans[] = {
  IR(6445, 27), // 0 PhysicalStorageBuffer64EXT
  IR(7356, 18), // 1 SubgroupEqMaskKHR
  IR(7411, 18), // 2 SubgroupGeMaskKHR
  IR(7444, 18), // 3 SubgroupGtMaskKHR
  IR(7477, 18), // 4 SubgroupLeMaskKHR
  IR(7510, 18), // 5 SubgroupLtMaskKHR
  IR(8484, 12), // 6 BaryCoordNV
  IR(8539, 19), // 7 BaryCoordNoPerspNV
  IR(8570, 15), // 8 FragmentSizeNV
  IR(8627, 22), // 9 InvocationsPerPixelNV
  IR(8755, 11), // 10 LaunchIdNV
  IR(8780, 13), // 11 LaunchSizeNV
  IR(8811, 17), // 12 WorldRayOriginNV
  IR(8849, 20), // 13 WorldRayDirectionNV
  IR(8888, 18), // 14 ObjectRayOriginNV
  IR(8928, 21), // 15 ObjectRayDirectionNV
  IR(8960, 10), // 16 RayTminNV
  IR(8981, 10), // 17 RayTmaxNV
  IR(9014, 22), // 18 InstanceCustomIndexNV
  IR(9053, 16), // 19 ObjectToWorldNV
  IR(9086, 16), // 20 WorldToObjectNV
  IR(9120, 10), // 21 HitKindNV
  IR(9351, 19), // 22 IncomingRayFlagsNV
  IR(9790, 24), // 23 DeviceBarrierValidINTEL
  IR(11273, 28), // 24 StorageUniformBufferBlock16
  IR(11336, 17), // 25 StorageUniform16
  IR(12387, 27), // 26 ShaderViewportIndexLayerNV
  IR(12431, 22), // 27 FragmentBarycentricNV
  IR(12484, 30), // 28 ComputeDerivativeGroupQuadsNV
  IR(12514, 14), // 29 ShadingRateNV
  IR(12558, 29), // 30 GroupNonUniformPartitionedNV
  IR(12604, 20), // 31 ShaderNonUniformEXT
  IR(12647, 26), // 32 RuntimeDescriptorArrayEXT
  IR(12709, 39), // 33 InputAttachmentArrayDynamicIndexingEXT
  IR(12787, 42), // 34 UniformTexelBufferArrayDynamicIndexingEXT
  IR(12868, 42), // 35 StorageTexelBufferArrayDynamicIndexingEXT
  IR(12947, 40), // 36 UniformBufferArrayNonUniformIndexingEXT
  IR(13023, 39), // 37 SampledImageArrayNonUniformIndexingEXT
  IR(13099, 40), // 38 StorageBufferArrayNonUniformIndexingEXT
  IR(13175, 39), // 39 StorageImageArrayNonUniformIndexingEXT
  IR(13253, 42), // 40 InputAttachmentArrayNonUniformIndexingEXT
  IR(13337, 45), // 41 UniformTexelBufferArrayNonUniformIndexingEXT
  IR(13424, 45), // 42 StorageTexelBufferArrayNonUniformIndexingEXT
  IR(13487, 21), // 43 VulkanMemoryModelKHR
  IR(13537, 32), // 44 VulkanMemoryModelDeviceScopeKHR
  IR(13569, 34), // 45 PhysicalStorageBufferAddressesEXT
  IR(13635, 31), // 46 ComputeDerivativeGroupLinearNV
  IR(13839, 28), // 47 DemoteToHelperInvocationEXT
  IR(13919, 29), // 48 RayTracingOpacityMicromapEXT
  IR(14224, 30), // 49 CooperativeMatrixReductionsNV
  IR(14326, 40), // 50 CooperativeMatrixPerElementOperationsNV
  IR(15129, 26), // 51 FPGAMemoryAttributesINTEL
  IR(15208, 32), // 52 ArbitraryPrecisionIntegersINTEL
  IR(15278, 37), // 53 ArbitraryPrecisionFloatingPointINTEL
  IR(15368, 22), // 54 FPGALoopControlsINTEL
  IR(15463, 24), // 55 FPGAMemoryAccessesINTEL
  IR(15515, 27), // 56 FPGAClusterAttributesINTEL
  IR(15557, 14), // 57 LoopFuseINTEL
  IR(15592, 20), // 58 FPGADSPControlINTEL
  IR(15679, 40), // 59 FPGAInvocationPipeliningAttributesINTEL
  IR(15744, 24), // 60 FPGABufferLocationINTEL
  IR(15803, 34), // 61 ArbitraryPrecisionFixedPointINTEL
  IR(15861, 23), // 62 USMStorageClassesINTEL
  IR(15914, 29), // 63 RuntimeAlignedAttributeINTEL
  IR(15957, 13), // 64 IOPipesINTEL
  IR(15990, 19), // 65 BlockingPipesINTEL
  IR(16023, 13), // 66 FPGARegINTEL
  IR(16055, 22), // 67 DotProductInputAllKHR
  IR(16099, 25), // 68 DotProductInput4x8BitKHR
  IR(16152, 31), // 69 DotProductInput4x8BitPackedKHR
  IR(16194, 14), // 70 DotProductKHR
  IR(16408, 13), // 71 OptNoneINTEL
  IR(16502, 18), // 72 SplitBarrierINTEL
  IR(16569, 29), // 73 FPGAClusterAttributesV2INTEL
  IR(16645, 18), // 74 TaskSequenceINTEL
  IR(16704, 24), // 75 FPGALatencyControlINTEL
  IR(16757, 28), // 76 FPGAArgumentInterfacesINTEL
  IR(16851, 35), // 77 GlobalVariableFPGADecorationsINTEL
  IR(18373, 10), // 78 Float16NV
  IR(18394, 10), // 79 Float32NV
  IR(18415, 10), // 80 Float64NV
  IR(18439, 13), // 81 SignedInt8NV
  IR(18467, 14), // 82 SignedInt16NV
  IR(18496, 14), // 83 SignedInt32NV
  IR(18525, 14), // 84 SignedInt64NV
  IR(18555, 15), // 85 UnsignedInt8NV
  IR(18587, 16), // 86 UnsignedInt16NV
  IR(18620, 16), // 87 UnsignedInt32NV
  IR(18653, 16), // 88 UnsignedInt64NV
  IR(18689, 19), // 89 SignedInt8PackedNV
  IR(18730, 21), // 90 UnsignedInt8PackedNV
  IR(18764, 12), // 91 FloatE4M3NV
  IR(18789, 12), // 92 FloatE5M2NV
  IR(19098, 11), // 93 RowMajorNV
  IR(19124, 14), // 94 ColumnMajorNV
  IR(19160, 21), // 95 InferencingOptimalNV
  IR(19200, 18), // 96 TrainingOptimalNV
  IR(20468, 15), // 97 PerPrimitiveNV
  IR(20516, 12), // 98 PerVertexNV
  IR(20539, 14), // 99 NonUniformEXT
  IR(20569, 19), // 100 RestrictPointerEXT
  IR(20603, 18), // 101 AliasedPointerEXT
  IR(20996, 24), // 102 HlslCounterBufferGOOGLE
  IR(21033, 19), // 103 HlslSemanticGOOGLE
  IR(21163, 14), // 104 RegisterINTEL
  IR(21190, 12), // 105 MemoryINTEL
  IR(21217, 14), // 106 NumbanksINTEL
  IR(21247, 15), // 107 BankwidthINTEL
  IR(21285, 22), // 108 MaxPrivateCopiesINTEL
  IR(21324, 16), // 109 SinglepumpINTEL
  IR(21357, 16), // 110 DoublepumpINTEL
  IR(21393, 19), // 111 MaxReplicatesINTEL
  IR(21433, 20), // 112 SimpleDualPortINTEL
  IR(21465, 11), // 113 MergeINTEL
  IR(21533, 14), // 114 BankBitsINTEL
  IR(21568, 20), // 115 ForcePow2DepthINTEL
  IR(21605, 16), // 116 StridesizeINTEL
  IR(21636, 14), // 117 WordsizeINTEL
  IR(21669, 18), // 118 TrueDualPortINTEL
  IR(21707, 19), // 119 BurstCoalesceINTEL
  IR(21742, 15), // 120 CacheSizeINTEL
  IR(21786, 28), // 121 DontStaticallyCoalesceINTEL
  IR(21829, 14), // 122 PrefetchINTEL
  IR(21861, 17), // 123 StallEnableINTEL
  IR(21904, 25), // 124 FuseLoopsInFunctionINTEL
  IR(21949, 19), // 125 MathOpDSPModeINTEL
  IR(22022, 24), // 126 InitiationIntervalINTEL
  IR(22067, 20), // 127 MaxConcurrencyINTEL
  IR(22108, 20), // 128 PipelineEnableINTEL
  IR(22149, 20), // 129 BufferLocationINTEL
  IR(22189, 19), // 130 IOPipeStorageINTEL
  IR(22367, 15), // 131 StallFreeINTEL
  IR(22465, 25), // 132 LatencyControlLabelINTEL
  IR(22521, 30), // 133 LatencyControlConstraintINTEL
  IR(22579, 27), // 134 ConduitKernelArgumentINTEL
  IR(22638, 31), // 135 RegisterMapKernelArgumentINTEL
  IR(22703, 33), // 136 MMHostInterfaceAddressWidthINTEL
  IR(22767, 30), // 137 MMHostInterfaceDataWidthINTEL
  IR(22826, 28), // 138 MMHostInterfaceLatencyINTEL
  IR(22923, 34), // 139 MMHostInterfaceReadWriteModeINTEL
  IR(22987, 29), // 140 MMHostInterfaceMaxBurstINTEL
  IR(23049, 32), // 141 MMHostInterfaceWaitRequestINTEL
  IR(23108, 26), // 142 StableKernelArgumentINTEL
  IR(23251, 14), // 143 InitModeINTEL
  IR(23294, 28), // 144 ImplementInRegisterMapINTEL
  IR(24690, 14), // 145 OutputLinesNV
  IR(24724, 19), // 146 OutputPrimitivesNV
  IR(24767, 23), // 147 DerivativeGroupQuadsNV
  IR(24815, 24), // 148 DerivativeGroupLinearNV
  IR(24858, 18), // 149 OutputTrianglesNV
  IR(25627, 16), // 150 RayGenerationNV
  IR(25659, 15), // 151 IntersectionNV
  IR(25684, 9), // 152 AnyHitNV
  IR(25707, 13), // 153 ClosestHitNV
  IR(25728, 7), // 154 MissNV
  IR(25747, 11), // 155 CallableNV
  IR(25934, 23), // 156 AllowContractFastINTEL
  IR(25970, 18), // 157 AllowReassocINTEL
  IR(26196, 20), // 158 RuntimeAlignedINTEL
  IR(26340, 20), // 159 PartitionedReduceNV
  IR(26388, 27), // 160 PartitionedInclusiveScanNV
  IR(26443, 27), // 161 PartitionedExclusiveScanNV
  IR(26574, 22), // 162 MakeTexelAvailableKHR
  IR(26613, 20), // 163 MakeTexelVisibleKHR
  IR(26649, 19), // 164 NonPrivateTexelKHR
  IR(26682, 17), // 165 VolatileTexelKHR
  IR(27241, 27), // 166 InitOnDeviceReprogramINTEL
  IR(27292, 23), // 167 InitOnDeviceResetINTEL
  IR(27634, 21), // 168 DependencyArrayINTEL
  IR(27674, 18), // 169 LoopCoalesceINTEL
  IR(27714, 21), // 170 MaxInterleavingINTEL
  IR(27762, 26), // 171 SpeculatedIterationsINTEL
  IR(27803, 14), // 172 NoFusionINTEL
  IR(27833, 15), // 173 LoopCountINTEL
  IR(27875, 26), // 174 MaxReinvocationDelayINTEL
  IR(28441, 24), // 175 MakePointerAvailableKHR
  IR(28484, 22), // 176 MakePointerVisibleKHR
  IR(28524, 21), // 177 NonPrivatePointerKHR
  IR(28611, 10), // 178 VulkanKHR
  IR(17902, 5), // 179 None
  IR(28794, 16), // 180 OutputMemoryKHR
  IR(28824, 17), // 181 MakeAvailableKHR
  IR(28853, 15), // 182 MakeVisibleKHR
  IR(28929, 28), // 183 PackedVectorFormat4x8BitKHR
  IR(29244, 24), // 184 SkipBuiltinPrimitivesNV
  IR(29311, 30), // 185 ForceOpacityMicromap2StateEXT
  IR(30462, 15), // 186 QueueFamilyKHR
  IR(30847, 15), // 187 CallableDataNV
  IR(30886, 23), // 188 IncomingCallableDataNV
  IR(30923, 13), // 189 RayPayloadNV
  IR(30952, 15), // 190 HitAttributeNV
  IR(30989, 21), // 191 IncomingRayPayloadNV
  IR(31032, 21), // 192 ShaderRecordBufferNV
  IR(31075, 25), // 193 PhysicalStorageBufferEXT
  IR(31201, 16), // 194 DeviceOnlyINTEL
  IR(31232, 14), // 195 HostOnlyINTEL
  IR(38487, 8), // 196 SDotKHR
  IR(38500, 8), // 197 UDotKHR
  IR(38514, 9), // 198 SUDotKHR
  IR(38534, 14), // 199 SDotAccSatKHR
  IR(38559, 14), // 200 UDotAccSatKHR
  IR(38585, 15), // 201 SUDotAccSatKHR
  IR(41324, 24), // 202 TypeCooperativeVectorNV
  IR(41521, 27), // 203 CooperativeMatrixConvertNV
  IR(41611, 27), // 204 GroupNonUniformPartitionNV
  IR(42693, 21), // 205 ReportIntersectionNV
  IR(42868, 28), // 206 TypeAccelerationStructureNV
  IR(42949, 23), // 207 RayQueryGetClusterIdNV
  IR(43410, 26), // 208 CooperativeMatrixReduceNV
  IR(43605, 32), // 209 CooperativeMatrixPerElementOpNV
  IR(45372, 21), // 210 DecorateStringGOOGLE
  IR(45414, 27), // 211 MemberDecorateStringGOOGLE
  IR(50671, 28), // 212 ArbitraryFloatSinCosPiINTEL
  IR(50724, 24), // 213 ArbitraryFloatCastINTEL
  IR(50780, 31), // 214 ArbitraryFloatCastFromIntINTEL
  IR(50841, 29), // 215 ArbitraryFloatCastToIntINTEL
  IR(50894, 23), // 216 ArbitraryFloatAddINTEL
  IR(50941, 23), // 217 ArbitraryFloatSubINTEL
  IR(50988, 23), // 218 ArbitraryFloatMulINTEL
  IR(51035, 23), // 219 ArbitraryFloatDivINTEL
  IR(51081, 22), // 220 ArbitraryFloatGTINTEL
  IR(51126, 22), // 221 ArbitraryFloatGEINTEL
  IR(51171, 22), // 222 ArbitraryFloatLTINTEL
  IR(51216, 22), // 223 ArbitraryFloatLEINTEL
  IR(51261, 22), // 224 ArbitraryFloatEQINTEL
  IR(51309, 25), // 225 ArbitraryFloatRecipINTEL
  IR(51360, 25), // 226 ArbitraryFloatRSqrtINTEL
  IR(51410, 24), // 227 ArbitraryFloatCbrtINTEL
  IR(51460, 25), // 228 ArbitraryFloatHypotINTEL
  IR(51510, 24), // 229 ArbitraryFloatSqrtINTEL
  IR(52194, 15), // 230 FixedSqrtINTEL
  IR(52226, 16), // 231 FixedRecipINTEL
  IR(52259, 16), // 232 FixedRsqrtINTEL
  IR(52290, 14), // 233 FixedSinINTEL
  IR(52319, 14), // 234 FixedCosINTEL
  IR(52351, 17), // 235 FixedSinCosINTEL
  IR(52385, 16), // 236 FixedSinPiINTEL
  IR(52418, 16), // 237 FixedCosPiINTEL
  IR(52454, 19), // 238 FixedSinCosPiINTEL
  IR(52488, 14), // 239 FixedLogINTEL
  IR(52517, 14), // 240 FixedExpINTEL
  IR(52561, 29), // 241 PtrCastToCrossWorkgroupINTEL
  IR(52620, 29), // 242 CrossWorkgroupCastToPtrINTEL
  IR(52672, 22), // 243 ReadPipeBlockingINTEL
  IR(52718, 23), // 244 WritePipeBlockingINTEL
  IR(53619, 26), // 245 ControlBarrierArriveINTEL
  IR(53667, 24), // 246 ControlBarrierWaitINTEL
  IR(53716, 24), // 247 TaskSequenceCreateINTEL
  IR(53764, 23), // 248 TaskSequenceAsyncINTEL
  IR(53809, 21), // 249 TaskSequenceGetINTEL
  IR(53856, 25), // 250 TaskSequenceReleaseINTEL
  IR(53904, 22), // 251 TypeTaskSequenceINTEL
};

// Array of capabilities, referenced by IndexRanges elsewhere.
// Contains all sequences of capabilities used in the grammar.
static const spv::Capability kCapabilitySpans[] = {
  spv::Capability::Kernel, // 0
  spv::Capability::Addresses, // 1
  spv::Capability::PhysicalStorageBufferAddresses, // 2
  spv::Capability::Shader, // 3
  spv::Capability::ClipDistance, // 4
  spv::Capability::CullDistance, // 5
  spv::Capability::Geometry, // 6
  spv::Capability::Tessellation, // 7
  spv::Capability::RayTracingNV, // 8
  spv::Capability::RayTracingKHR, // 9
  spv::Capability::MeshShadingNV, // 10
  spv::Capability::MeshShadingEXT, // 11
  spv::Capability::Geometry, // 12
  spv::Capability::Tessellation, // 13
  spv::Capability::Geometry, // 14
  spv::Capability::ShaderLayer, // 15
  spv::Capability::ShaderViewportIndexLayerEXT, // 16
  spv::Capability::MeshShadingNV, // 17
  spv::Capability::MeshShadingEXT, // 18
  spv::Capability::MultiViewport, // 19
  spv::Capability::ShaderViewportIndex, // 20
  spv::Capability::ShaderViewportIndexLayerEXT, // 21
  spv::Capability::MeshShadingNV, // 22
  spv::Capability::MeshShadingEXT, // 23
  spv::Capability::Tessellation, // 24
  spv::Capability::SampleRateShading, // 25
  spv::Capability::Kernel, // 26
  spv::Capability::GroupNonUniform, // 27
  spv::Capability::SubgroupBallotKHR, // 28
  spv::Capability::Kernel, // 29
  spv::Capability::GroupNonUniform, // 30
  spv::Capability::CoreBuiltinsARM, // 31
  spv::Capability::SubgroupBallotKHR, // 32
  spv::Capability::GroupNonUniformBallot, // 33
  spv::Capability::DrawParameters, // 34
  spv::Capability::DrawParameters, // 35
  spv::Capability::MeshShadingNV, // 36
  spv::Capability::MeshShadingEXT, // 37
  spv::Capability::FragmentShadingRateKHR, // 38
  spv::Capability::DeviceGroup, // 39
  spv::Capability::MultiView, // 40
  spv::Capability::TileShadingQCOM, // 41
  spv::Capability::StencilExportEXT, // 42
  spv::Capability::ShaderEnqueueAMDX, // 43
  spv::Capability::DescriptorHeapEXT, // 44
  spv::Capability::RayTracingMultiLevelAccelerationStructureAMDX, // 45
  spv::Capability::ShaderViewportMaskNV, // 46
  spv::Capability::MeshShadingNV, // 47
  spv::Capability::ShaderStereoViewNV, // 48
  spv::Capability::PerViewAttributesNV, // 49
  spv::Capability::MeshShadingNV, // 50
  spv::Capability::FragmentFullyCoveredEXT, // 51
  spv::Capability::MeshShadingNV, // 52
  spv::Capability::FragmentBarycentricKHR, // 53
  spv::Capability::FragmentDensityEXT, // 54
  spv::Capability::MeshShadingEXT, // 55
  spv::Capability::RayTracingNV, // 56
  spv::Capability::RayTracingKHR, // 57
  spv::Capability::RayTracingNV, // 58
  spv::Capability::RayTracingMotionBlurNV, // 59
  spv::Capability::RayTracingPositionFetchKHR, // 60
  spv::Capability::RayTracingDisplacementMicromapNV, // 61
  spv::Capability::RayTracingKHR, // 62
  spv::Capability::RayTracingSpheresGeometryNV, // 63
  spv::Capability::RayTracingLinearSweptSpheresGeometryNV, // 64
  spv::Capability::ShaderSMBuiltinsNV, // 65
  spv::Capability::RayTracingClusterAccelerationStructureNV, // 66
  spv::Capability::RayCullMaskKHR, // 67
  spv::Capability::DeviceBarrierINTEL, // 68
  spv::Capability::Matrix, // 69
  spv::Capability::Int64, // 70
  spv::Capability::ImageBasic, // 71
  spv::Capability::Geometry, // 72
  spv::Capability::SampledCubeArray, // 73
  spv::Capability::SampledRect, // 74
  spv::Capability::Sampled1D, // 75
  spv::Capability::SampledBuffer, // 76
  spv::Capability::DeviceEnqueue, // 77
  spv::Capability::Pipes, // 78
  spv::Capability::GroupNonUniform, // 79
  spv::Capability::Float8EXT, // 80
  spv::Capability::CooperativeMatrixKHR, // 81
  spv::Capability::WorkgroupMemoryExplicitLayoutKHR, // 82
  spv::Capability::StorageBuffer16BitAccess, // 83
  spv::Capability::VariablePointersStorageBuffer, // 84
  spv::Capability::AtomicStorage, // 85
  spv::Capability::StorageBuffer8BitAccess, // 86
  spv::Capability::RayQueryKHR, // 87
  spv::Capability::RayTracingKHR, // 88
  spv::Capability::CooperativeMatrixKHR, // 89
  spv::Capability::Int4TypeINTEL, // 90
  spv::Capability::CooperativeMatrixKHR, // 91
  spv::Capability::BFloat16TypeKHR, // 92
  spv::Capability::BFloat16TypeKHR, // 93
  spv::Capability::CooperativeMatrixKHR, // 94
  spv::Capability::UntypedPointersKHR, // 95
  spv::Capability::Linkage, // 96
  spv::Capability::RayQueryKHR, // 97
  spv::Capability::MultiViewport, // 98
  spv::Capability::ShaderViewportIndexLayerEXT, // 99
  spv::Capability::ShaderViewportMaskNV, // 100
  spv::Capability::InputAttachment, // 101
  spv::Capability::ImageBuffer, // 102
  spv::Capability::ShaderNonUniform, // 103
  spv::Capability::InputAttachment, // 104
  spv::Capability::ShaderNonUniform, // 105
  spv::Capability::SampledBuffer, // 106
  spv::Capability::ShaderNonUniform, // 107
  spv::Capability::ImageBuffer, // 108
  spv::Capability::ShaderNonUniform, // 109
  spv::Capability::CooperativeMatrixBlockLoadsNV, // 110
  spv::Capability::CooperativeVectorEXT, // 111
  spv::Capability::VectorAnyINTEL, // 112
  spv::Capability::Int8, // 113
  spv::Capability::FPGAClusterAttributesALTERA, // 114
  spv::Capability::FPGAKernelAttributesINTEL, // 115
  spv::Capability::Subgroup2DBlockIOINTEL, // 116
  spv::Capability::VariableLengthArrayINTEL, // 117
  spv::Capability::UntypedPointersKHR, // 118
  spv::Capability::SpecConditionalINTEL, // 119
  spv::Capability::Int16, // 120
  spv::Capability::AtomicInt16CompareExchangeINTEL, // 121
  spv::Capability::Float16, // 122
  spv::Capability::Float8EXT, // 123
  spv::Capability::CooperativeMatrixLayoutsARM, // 124
  spv::Capability::Shader, // 125
  spv::Capability::Kernel, // 126
  spv::Capability::Shader, // 127
  spv::Capability::UniformDecoration, // 128
  spv::Capability::GeometryStreams, // 129
  spv::Capability::TransformFeedback, // 130
  spv::Capability::Kernel, // 131
  spv::Capability::FloatControls2, // 132
  spv::Capability::ConstantDataKHR, // 133
  spv::Capability::SampleMaskOverrideCoverageNV, // 134
  spv::Capability::GeometryShaderPassthroughNV, // 135
  spv::Capability::MeshShadingNV, // 136
  spv::Capability::MeshShadingEXT, // 137
  spv::Capability::PushConstantBanksNV, // 138
  spv::Capability::ShaderInvocationReorderNV, // 139
  spv::Capability::ShaderInvocationReorderEXT, // 140
  spv::Capability::BindlessTextureNV, // 141
  spv::Capability::CooperativeMatrixConversionsEXT, // 142
  spv::Capability::VectorComputeINTEL, // 143
  spv::Capability::IndirectReferencesINTEL, // 144
  spv::Capability::AsmINTEL, // 145
  spv::Capability::FunctionFloatControlINTEL, // 146
  spv::Capability::FPGAMemoryAttributesALTERA, // 147
  spv::Capability::FPGAMemoryAccessesALTERA, // 148
  spv::Capability::LoopFuseALTERA, // 149
  spv::Capability::FPGADSPControlALTERA, // 150
  spv::Capability::MemoryAccessAliasingINTEL, // 151
  spv::Capability::FPGAInvocationPipeliningAttributesALTERA, // 152
  spv::Capability::FPGABufferLocationALTERA, // 153
  spv::Capability::IOPipesALTERA, // 154
  spv::Capability::FPGAClusterAttributesV2ALTERA, // 155
  spv::Capability::FPMaxErrorINTEL, // 156
  spv::Capability::FPGALatencyControlALTERA, // 157
  spv::Capability::FPGAArgumentInterfacesALTERA, // 158
  spv::Capability::GlobalVariableHostAccessINTEL, // 159
  spv::Capability::GlobalVariableFPGADecorationsALTERA, // 160
  spv::Capability::CacheControlsINTEL, // 161
  spv::Capability::IntrinsicSAMSUNG, // 162
  spv::Capability::TileImageColorReadAccessEXT, // 163
  spv::Capability::Geometry, // 164
  spv::Capability::Tessellation, // 165
  spv::Capability::MeshShadingNV, // 166
  spv::Capability::MeshShadingEXT, // 167
  spv::Capability::Geometry, // 168
  spv::Capability::MeshShadingNV, // 169
  spv::Capability::MeshShadingEXT, // 170
  spv::Capability::SubgroupDispatch, // 171
  spv::Capability::TileImageDepthReadAccessEXT, // 172
  spv::Capability::TileImageStencilReadAccessEXT, // 173
  spv::Capability::SampleMaskPostDepthCoverage, // 174
  spv::Capability::DenormPreserve, // 175
  spv::Capability::DenormFlushToZero, // 176
  spv::Capability::SignedZeroInfNanPreserve, // 177
  spv::Capability::RoundingModeRTE, // 178
  spv::Capability::RoundingModeRTZ, // 179
  spv::Capability::SubgroupSizeQCOM, // 180
  spv::Capability::QuadControlKHR, // 181
  spv::Capability::PoisonFreezeKHR, // 182
  spv::Capability::ComputeDerivativeGroupQuadsKHR, // 183
  spv::Capability::ComputeDerivativeGroupLinearKHR, // 184
  spv::Capability::FragmentShaderPixelInterlockEXT, // 185
  spv::Capability::FragmentShaderSampleInterlockEXT, // 186
  spv::Capability::FragmentShaderShadingRateInterlockEXT, // 187
  spv::Capability::Shader64BitIndexingEXT, // 188
  spv::Capability::RoundToInfinityINTEL, // 189
  spv::Capability::KernelAttributesINTEL, // 190
  spv::Capability::FloatControls2, // 191
  spv::Capability::RayTracingOpacityMicromapExecutionModeKHR, // 192
  spv::Capability::FPGAKernelAttributesv2INTEL, // 193
  spv::Capability::RegisterLimitsINTEL, // 194
  spv::Capability::Float6EXT, // 195
  spv::Capability::Float4EXT, // 196
  spv::Capability::Float8UnsignedE8M0EXT, // 197
  spv::Capability::MXInt8EXT, // 198
  spv::Capability::FloatControls2, // 199
  spv::Capability::FPFastMathModeINTEL, // 200
  spv::Capability::OptNoneEXT, // 201
  spv::Capability::RuntimeAlignedAttributeALTERA, // 202
  spv::Capability::Kernel, // 203
  spv::Capability::GroupNonUniformArithmetic, // 204
  spv::Capability::GroupNonUniformBallot, // 205
  spv::Capability::GroupNonUniformClustered, // 206
  spv::Capability::GroupNonUniformPartitionedEXT, // 207
  spv::Capability::ImageGatherExtended, // 208
  spv::Capability::MinLod, // 209
  spv::Capability::VulkanMemoryModel, // 210
  spv::Capability::WeakLinkageAMD, // 211
  spv::Capability::FPGALoopControlsALTERA, // 212
  spv::Capability::Float8MatrixMultiplyAccumulateINTEL, // 213
  spv::Capability::Float4MatrixMultiplyAccumulateINTEL, // 214
  spv::Capability::ArbitraryPrecisionFixedPointALTERA, // 215
  spv::Capability::RawAccessChainsNV, // 216
  spv::Capability::RayTraversalPrimitiveCullingKHR, // 217
  spv::Capability::RayTracingOpacityMicromapKHR, // 218
  spv::Capability::StorageImageExtendedFormats, // 219
  spv::Capability::Int64ImageEXT, // 220
  spv::Capability::VectorImageOperationsQCOM, // 221
  spv::Capability::Shader, // 222
  spv::Capability::VectorComputeINTEL, // 223
  spv::Capability::GenericPointer, // 224
  spv::Capability::FunctionPointersINTEL, // 225
  spv::Capability::USMStorageClassesALTERA, // 226
  spv::Capability::CooperativeMatrixTensorAddressingNV, // 227
  spv::Capability::CooperativeMatrixDecodeVectorNV, // 228
  spv::Capability::TensorsARM, // 229
  spv::Capability::Addresses, // 230
  spv::Capability::PhysicalStorageBufferAddresses, // 231
  spv::Capability::LiteralSampler, // 232
  spv::Capability::Addresses, // 233
  spv::Capability::UntypedPointersKHR, // 234
  spv::Capability::Addresses, // 235
  spv::Capability::VariablePointers, // 236
  spv::Capability::VariablePointersStorageBuffer, // 237
  spv::Capability::PhysicalStorageBufferAddresses, // 238
  spv::Capability::Kernel, // 239
  spv::Capability::ImageQuery, // 240
  spv::Capability::ImageQuery, // 241
  spv::Capability::Shader, // 242
  spv::Capability::BitInstructions, // 243
  spv::Capability::DerivativeControl, // 244
  spv::Capability::Groups, // 245
  spv::Capability::SparseResidency, // 246
  spv::Capability::PipeStorage, // 247
  spv::Capability::NamedBarrier, // 248
  spv::Capability::GroupNonUniformVote, // 249
  spv::Capability::GroupNonUniformBallot, // 250
  spv::Capability::GroupNonUniformShuffle, // 251
  spv::Capability::GroupNonUniformShuffleRelative, // 252
  spv::Capability::GroupNonUniformArithmetic, // 253
  spv::Capability::GroupNonUniformClustered, // 254
  spv::Capability::GroupNonUniformPartitionedEXT, // 255
  spv::Capability::GroupNonUniformQuad, // 256
  spv::Capability::Addresses, // 257
  spv::Capability::VariablePointers, // 258
  spv::Capability::VariablePointersStorageBuffer, // 259
  spv::Capability::GraphARM, // 260
  spv::Capability::BitcastExtractEXT, // 261
  spv::Capability::SubgroupBallotKHR, // 262
  spv::Capability::FMAKHR, // 263
  spv::Capability::SubgroupVoteKHR, // 264
  spv::Capability::GroupNonUniformRotateKHR, // 265
  spv::Capability::RayTracingKHR, // 266
  spv::Capability::RayQueryKHR, // 267
  spv::Capability::DotProduct, // 268
  spv::Capability::ReplicatedCompositesEXT, // 269
  spv::Capability::TextureSampleWeightedQCOM, // 270
  spv::Capability::TextureBoxFilterQCOM, // 271
  spv::Capability::TextureBlockMatchQCOM, // 272
  spv::Capability::CooperativeMatrixConversionQCOM, // 273
  spv::Capability::TextureBlockMatch2QCOM, // 274
  spv::Capability::BFloat16MulAddQCOM, // 275
  spv::Capability::ImageGatherLinearQCOM, // 276
  spv::Capability::ImageGatherExtendedModesQCOM, // 277
  spv::Capability::FragmentMaskAMD, // 278
  spv::Capability::ShaderClockKHR, // 279
  spv::Capability::AbortKHR, // 280
  spv::Capability::RayQueryMultiLevelAccelerationStructureAMDX, // 281
  spv::Capability::ImageFootprintNV, // 282
  spv::Capability::CooperativeVectorNV, // 283
  spv::Capability::LongVectorEXT, // 284
  spv::Capability::CooperativeVectorNV, // 285
  spv::Capability::CooperativeVectorTrainingNV, // 286
  spv::Capability::CooperativeMatrixConversionsEXT, // 287
  spv::Capability::CooperativeMatrixConversionsNV, // 288
  spv::Capability::DisplacementMicromapNV, // 289
  spv::Capability::RayQueryPositionFetchKHR, // 290
  spv::Capability::RayTracingNV, // 291
  spv::Capability::RayTracingKHR, // 292
  spv::Capability::RayQueryKHR, // 293
  spv::Capability::DisplacementMicromapNV, // 294
  spv::Capability::CooperativeMatrixNV, // 295
  spv::Capability::CooperativeMatrixGetCoordinateEXT, // 296
  spv::Capability::FragmentShaderSampleInterlockEXT, // 297
  spv::Capability::FragmentShaderPixelInterlockEXT, // 298
  spv::Capability::FragmentShaderShadingRateInterlockEXT, // 299
  spv::Capability::CooperativeMatrixReductionsEXT, // 300
  spv::Capability::CooperativeMatrixPerElementOperationsEXT, // 301
  spv::Capability::TensorAddressingNV, // 302
  spv::Capability::DemoteToHelperInvocation, // 303
  spv::Capability::CooperativeVectorEXT, // 304
  spv::Capability::CooperativeVectorTrainingEXT, // 305
  spv::Capability::CooperativeMatrixConversionsNV, // 306
  spv::Capability::CooperativeVectorTrainingEXT, // 307
  spv::Capability::SubgroupShuffleINTEL, // 308
  spv::Capability::SubgroupBufferBlockIOINTEL, // 309
  spv::Capability::SubgroupImageBlockIOINTEL, // 310
  spv::Capability::SubgroupImageMediaBlockIOINTEL, // 311
  spv::Capability::IntegerFunctions2INTEL, // 312
  spv::Capability::AtomicFloat16MinMaxEXT, // 313
  spv::Capability::AtomicFloat32MinMaxEXT, // 314
  spv::Capability::AtomicFloat64MinMaxEXT, // 315
  spv::Capability::AtomicFloat16VectorNV, // 316
  spv::Capability::ExpectAssumeKHR, // 317
  spv::Capability::SubgroupAvcMotionEstimationINTEL, // 318
  spv::Capability::SubgroupAvcMotionEstimationINTEL, // 319
  spv::Capability::SubgroupAvcMotionEstimationIntraINTEL, // 320
  spv::Capability::SubgroupAvcMotionEstimationINTEL, // 321
  spv::Capability::SubgroupAvcMotionEstimationChromaINTEL, // 322
  spv::Capability::VariableLengthArrayINTEL, // 323
  spv::Capability::ArbitraryPrecisionFloatingPointALTERA, // 324
  spv::Capability::UnstructuredLoopControlsINTEL, // 325
  spv::Capability::BlockingPipesALTERA, // 326
  spv::Capability::FPGARegALTERA, // 327
  spv::Capability::AtomicFloat16AddEXT, // 328
  spv::Capability::AtomicFloat32AddEXT, // 329
  spv::Capability::AtomicFloat64AddEXT, // 330
  spv::Capability::AtomicFloat16VectorNV, // 331
  spv::Capability::LongCompositesINTEL, // 332
  spv::Capability::BFloat16ConversionINTEL, // 333
  spv::Capability::SplitBarrierEXT, // 334
  spv::Capability::ArithmeticFenceEXT, // 335
  spv::Capability::TaskSequenceALTERA, // 336
  spv::Capability::SubgroupBitcastShuffleINTEL, // 337
  spv::Capability::FloatConversionsFToFINTEL, // 338
  spv::Capability::FloatConversionsFToSINTEL, // 339
  spv::Capability::SubgroupBufferPrefetchINTEL, // 340
  spv::Capability::Subgroup2DBlockTransformINTEL, // 341
  spv::Capability::Subgroup2DBlockTransposeINTEL, // 342
  spv::Capability::SubgroupMatrixMultiplyAccumulateINTEL, // 343
  spv::Capability::TernaryBitwiseFunctionINTEL, // 344
  spv::Capability::UntypedVariableLengthArrayINTEL, // 345
  spv::Capability::FunctionVariantsINTEL, // 346
  spv::Capability::PredicatedIOINTEL, // 347
  spv::Capability::PauseINTEL, // 348
  spv::Capability::GroupUniformArithmeticKHR, // 349
  spv::Capability::TensorFloat32RoundingINTEL, // 350
  spv::Capability::MaskedGatherScatterINTEL, // 351
  spv::Capability::BindlessImagesINTEL, // 352
  spv::Capability::DotProductFloat16AccFloat32VALVE, // 353
  spv::Capability::DotProductBFloat16AccVALVE, // 354
  spv::Capability::DotProductFloat16AccFloat16VALVE, // 355
  spv::Capability::DotProductBFloat16AccVALVE, // 356
  spv::Capability::DotProductFloat8AccFloat32VALVE, // 357
  spv::Capability::Float64, // 358
  spv::Capability::InterpolationFunction, // 359
};

// Array of extensions, referenced by IndexRanges elsewhere.
// Contains all sequences of extensions used in the grammar.
static const spvtools::Extension kExtensionSpans[] = {
  spvtools::Extension::kSPV_EXT_physical_storage_buffer, // 0
  spvtools::Extension::kSPV_KHR_physical_storage_buffer, // 1
  spvtools::Extension::kSPV_KHR_shader_ballot, // 2
  spvtools::Extension::kSPV_KHR_shader_draw_parameters, // 3
  spvtools::Extension::kSPV_KHR_shader_draw_parameters, // 4
  spvtools::Extension::kSPV_NV_mesh_shader, // 5
  spvtools::Extension::kSPV_EXT_mesh_shader, // 6
  spvtools::Extension::kSPV_KHR_fragment_shading_rate, // 7
  spvtools::Extension::kSPV_KHR_device_group, // 8
  spvtools::Extension::kSPV_KHR_multiview, // 9
  spvtools::Extension::kSPV_AMD_shader_explicit_vertex_parameter, // 10
  spvtools::Extension::kSPV_EXT_shader_stencil_export, // 11
  spvtools::Extension::kSPV_NV_viewport_array2, // 12
  spvtools::Extension::kSPV_NV_mesh_shader, // 13
  spvtools::Extension::kSPV_NV_stereo_view_rendering, // 14
  spvtools::Extension::kSPV_NVX_multiview_per_view_attributes, // 15
  spvtools::Extension::kSPV_NV_mesh_shader, // 16
  spvtools::Extension::kSPV_EXT_fragment_fully_covered, // 17
  spvtools::Extension::kSPV_NV_mesh_shader, // 18
  spvtools::Extension::kSPV_NV_fragment_shader_barycentric, // 19
  spvtools::Extension::kSPV_KHR_fragment_shader_barycentric, // 20
  spvtools::Extension::kSPV_EXT_fragment_invocation_density, // 21
  spvtools::Extension::kSPV_NV_shading_rate, // 22
  spvtools::Extension::kSPV_EXT_mesh_shader, // 23
  spvtools::Extension::kSPV_NV_ray_tracing, // 24
  spvtools::Extension::kSPV_KHR_ray_tracing, // 25
  spvtools::Extension::kSPV_NV_ray_tracing, // 26
  spvtools::Extension::kSPV_NV_ray_tracing_motion_blur, // 27
  spvtools::Extension::kSPV_KHR_ray_tracing, // 28
  spvtools::Extension::kSPV_NV_linear_swept_spheres, // 29
  spvtools::Extension::kSPV_NV_shader_sm_builtins, // 30
  spvtools::Extension::kSPV_NV_cluster_acceleration_structure, // 31
  spvtools::Extension::kSPV_KHR_ray_cull_mask, // 32
  spvtools::Extension::kSPV_AMD_shader_ballot, // 33
  spvtools::Extension::kSPV_ARM_core_builtins, // 34
  spvtools::Extension::kSPV_EXT_shader_tile_image, // 35
  spvtools::Extension::kSPV_ARM_tensors, // 36
  spvtools::Extension::kSPV_ARM_graph, // 37
  spvtools::Extension::kSPV_ARM_cooperative_matrix_layouts, // 38
  spvtools::Extension::kSPV_EXT_float8, // 39
  spvtools::Extension::kSPV_EXT_ocp_microscaling_types, // 40
  spvtools::Extension::kSPV_KHR_workgroup_memory_explicit_layout, // 41
  spvtools::Extension::kSPV_KHR_subgroup_vote, // 42
  spvtools::Extension::kSPV_KHR_16bit_storage, // 43
  spvtools::Extension::kSPV_KHR_variable_pointers, // 44
  spvtools::Extension::kSPV_KHR_shader_atomic_counter_ops, // 45
  spvtools::Extension::kSPV_KHR_post_depth_coverage, // 46
  spvtools::Extension::kSPV_KHR_8bit_storage, // 47
  spvtools::Extension::kSPV_KHR_float_controls, // 48
  spvtools::Extension::kSPV_KHR_ray_query, // 49
  spvtools::Extension::kSPV_KHR_untyped_pointers, // 50
  spvtools::Extension::kSPV_KHR_ray_query, // 51
  spvtools::Extension::kSPV_KHR_ray_tracing, // 52
  spvtools::Extension::kSPV_QCOM_image_processing, // 53
  spvtools::Extension::kSPV_QCOM_tile_shading, // 54
  spvtools::Extension::kSPV_QCOM_cooperative_matrix_conversion, // 55
  spvtools::Extension::kSPV_QCOM_image_processing2, // 56
  spvtools::Extension::kSPV_QCOM_bfloat16_muladd, // 57
  spvtools::Extension::kSPV_QCOM_subgroup_size, // 58
  spvtools::Extension::kSPV_QCOM_image_vector_read_write, // 59
  spvtools::Extension::kSPV_QCOM_multiple_wait_queues, // 60
  spvtools::Extension::kSPV_QCOM_image_processing3, // 61
  spvtools::Extension::kSPV_AMD_gpu_shader_half_float_fetch, // 62
  spvtools::Extension::kSPV_AMD_texture_gather_bias_lod, // 63
  spvtools::Extension::kSPV_AMD_shader_fragment_mask, // 64
  spvtools::Extension::kSPV_AMD_shader_image_load_store_lod, // 65
  spvtools::Extension::kSPV_EXT_shader_image_int64, // 66
  spvtools::Extension::kSPV_KHR_shader_clock, // 67
  spvtools::Extension::kSPV_AMDX_shader_enqueue, // 68
  spvtools::Extension::kSPV_KHR_quad_control, // 69
  spvtools::Extension::kSPV_INTEL_int4, // 70
  spvtools::Extension::kSPV_KHR_bfloat16, // 71
  spvtools::Extension::kSPV_KHR_abort, // 72
  spvtools::Extension::kSPV_EXT_descriptor_heap, // 73
  spvtools::Extension::kSPV_KHR_constant_data, // 74
  spvtools::Extension::kSPV_KHR_poison_freeze, // 75
  spvtools::Extension::kSPV_AMD_weak_linkage, // 76
  spvtools::Extension::kSPV_AMDX_multi_level_acceleration_structure, // 77
  spvtools::Extension::kSPV_NV_sample_mask_override_coverage, // 78
  spvtools::Extension::kSPV_NV_geometry_shader_passthrough, // 79
  spvtools::Extension::kSPV_EXT_shader_viewport_index_layer, // 80
  spvtools::Extension::kSPV_NV_viewport_array2, // 81
  spvtools::Extension::kSPV_NV_viewport_array2, // 82
  spvtools::Extension::kSPV_NVX_multiview_per_view_attributes, // 83
  spvtools::Extension::kSPV_NV_shader_image_footprint, // 84
  spvtools::Extension::kSPV_NV_compute_shader_derivatives, // 85
  spvtools::Extension::kSPV_KHR_compute_shader_derivatives, // 86
  spvtools::Extension::kSPV_NV_shader_subgroup_partitioned, // 87
  spvtools::Extension::kSPV_EXT_shader_subgroup_partitioned, // 88
  spvtools::Extension::kSPV_EXT_descriptor_indexing, // 89
  spvtools::Extension::kSPV_KHR_ray_tracing_position_fetch, // 90
  spvtools::Extension::kSPV_KHR_vulkan_memory_model, // 91
  spvtools::Extension::kSPV_NV_cooperative_matrix, // 92
  spvtools::Extension::kSPV_EXT_fragment_shader_interlock, // 93
  spvtools::Extension::kSPV_EXT_demote_to_helper_invocation, // 94
  spvtools::Extension::kSPV_NV_displacement_micromap, // 95
  spvtools::Extension::kSPV_KHR_opacity_micromap, // 96
  spvtools::Extension::kSPV_EXT_opacity_micromap, // 97
  spvtools::Extension::kSPV_NV_shader_invocation_reorder, // 98
  spvtools::Extension::kSPV_EXT_shader_invocation_reorder, // 99
  spvtools::Extension::kSPV_NV_bindless_texture, // 100
  spvtools::Extension::kSPV_NV_cooperative_vector, // 101
  spvtools::Extension::kSPV_NV_shader_atomic_fp16_vector, // 102
  spvtools::Extension::kSPV_NV_raw_access_chains, // 103
  spvtools::Extension::kSPV_NV_push_constant_bank, // 104
  spvtools::Extension::kSPV_EXT_long_vector, // 105
  spvtools::Extension::kSPV_EXT_shader_64bit_indexing, // 106
  spvtools::Extension::kSPV_EXT_cooperative_matrix_maintenance1, // 107
  spvtools::Extension::kSPV_EXT_cooperative_matrix_maintenance1, // 108
  spvtools::Extension::kSPV_NV_cooperative_matrix2, // 109
  spvtools::Extension::kSPV_NV_cooperative_matrix2, // 110
  spvtools::Extension::kSPV_NV_tensor_addressing, // 111
  spvtools::Extension::kSPV_NV_cooperative_matrix_decode_vector, // 112
  spvtools::Extension::kSPV_EXT_cooperative_vector, // 113
  spvtools::Extension::kSPV_INTEL_subgroups, // 114
  spvtools::Extension::kSPV_INTEL_media_block_io, // 115
  spvtools::Extension::kSPV_INTEL_float_controls2, // 116
  spvtools::Extension::kSPV_INTEL_shader_integer_functions2, // 117
  spvtools::Extension::kSPV_INTEL_function_pointers, // 118
  spvtools::Extension::kSPV_INTEL_inline_assembly, // 119
  spvtools::Extension::kSPV_EXT_shader_atomic_float_min_max, // 120
  spvtools::Extension::kSPV_INTEL_vector_compute, // 121
  spvtools::Extension::kSPV_KHR_expect_assume, // 122
  spvtools::Extension::kSPV_INTEL_device_side_avc_motion_estimation, // 123
  spvtools::Extension::kSPV_INTEL_variable_length_array, // 124
  spvtools::Extension::kSPV_ALTERA_fpga_memory_attributes, // 125
  spvtools::Extension::kSPV_INTEL_fpga_memory_attributes, // 126
  spvtools::Extension::kSPV_INTEL_fp_fast_math_mode, // 127
  spvtools::Extension::kSPV_ALTERA_arbitrary_precision_integers, // 128
  spvtools::Extension::kSPV_INTEL_arbitrary_precision_integers, // 129
  spvtools::Extension::kSPV_ALTERA_arbitrary_precision_floating_point, // 130
  spvtools::Extension::kSPV_INTEL_arbitrary_precision_floating_point, // 131
  spvtools::Extension::kSPV_INTEL_unstructured_loop_controls, // 132
  spvtools::Extension::kSPV_ALTERA_fpga_loop_controls, // 133
  spvtools::Extension::kSPV_INTEL_fpga_loop_controls, // 134
  spvtools::Extension::kSPV_INTEL_kernel_attributes, // 135
  spvtools::Extension::kSPV_ALTERA_fpga_memory_accesses, // 136
  spvtools::Extension::kSPV_INTEL_fpga_memory_accesses, // 137
  spvtools::Extension::kSPV_ALTERA_fpga_cluster_attributes, // 138
  spvtools::Extension::kSPV_INTEL_fpga_cluster_attributes, // 139
  spvtools::Extension::kSPV_ALTERA_loop_fuse, // 140
  spvtools::Extension::kSPV_INTEL_loop_fuse, // 141
  spvtools::Extension::kSPV_ALTERA_fpga_dsp_control, // 142
  spvtools::Extension::kSPV_INTEL_fpga_dsp_control, // 143
  spvtools::Extension::kSPV_INTEL_memory_access_aliasing, // 144
  spvtools::Extension::kSPV_ALTERA_fpga_invocation_pipelining_attributes, // 145
  spvtools::Extension::kSPV_INTEL_fpga_invocation_pipelining_attributes, // 146
  spvtools::Extension::kSPV_ALTERA_fpga_buffer_location, // 147
  spvtools::Extension::kSPV_INTEL_fpga_buffer_location, // 148
  spvtools::Extension::kSPV_ALTERA_arbitrary_precision_fixed_point, // 149
  spvtools::Extension::kSPV_INTEL_arbitrary_precision_fixed_point, // 150
  spvtools::Extension::kSPV_ALTERA_usm_storage_classes, // 151
  spvtools::Extension::kSPV_INTEL_usm_storage_classes, // 152
  spvtools::Extension::kSPV_ALTERA_runtime_aligned, // 153
  spvtools::Extension::kSPV_INTEL_runtime_aligned, // 154
  spvtools::Extension::kSPV_ALTERA_io_pipes, // 155
  spvtools::Extension::kSPV_INTEL_io_pipes, // 156
  spvtools::Extension::kSPV_ALTERA_blocking_pipes, // 157
  spvtools::Extension::kSPV_INTEL_blocking_pipes, // 158
  spvtools::Extension::kSPV_ALTERA_fpga_reg, // 159
  spvtools::Extension::kSPV_INTEL_fpga_reg, // 160
  spvtools::Extension::kSPV_KHR_integer_dot_product, // 161
  spvtools::Extension::kSPV_KHR_cooperative_matrix, // 162
  spvtools::Extension::kSPV_EXT_replicated_composites, // 163
  spvtools::Extension::kSPV_KHR_bit_instructions, // 164
  spvtools::Extension::kSPV_KHR_subgroup_rotate, // 165
  spvtools::Extension::kSPV_KHR_float_controls2, // 166
  spvtools::Extension::kSPV_KHR_fma, // 167
  spvtools::Extension::kSPV_KHR_opacity_micromap, // 168
  spvtools::Extension::kSPV_EXT_shader_atomic_float_add, // 169
  spvtools::Extension::kSPV_INTEL_long_composites, // 170
  spvtools::Extension::kSPV_EXT_optnone, // 171
  spvtools::Extension::kSPV_INTEL_optnone, // 172
  spvtools::Extension::kSPV_EXT_shader_atomic_float16_add, // 173
  spvtools::Extension::kSPV_INTEL_debug_module, // 174
  spvtools::Extension::kSPV_INTEL_bfloat16_conversion, // 175
  spvtools::Extension::kSPV_EXT_split_barrier, // 176
  spvtools::Extension::kSPV_INTEL_split_barrier, // 177
  spvtools::Extension::kSPV_EXT_arithmetic_fence, // 178
  spvtools::Extension::kSPV_ALTERA_task_sequence, // 179
  spvtools::Extension::kSPV_INTEL_task_sequence, // 180
  spvtools::Extension::kSPV_INTEL_fp_max_error, // 181
  spvtools::Extension::kSPV_ALTERA_fpga_latency_control, // 182
  spvtools::Extension::kSPV_INTEL_fpga_latency_control, // 183
  spvtools::Extension::kSPV_ALTERA_fpga_argument_interfaces, // 184
  spvtools::Extension::kSPV_INTEL_fpga_argument_interfaces, // 185
  spvtools::Extension::kSPV_INTEL_device_barrier, // 186
  spvtools::Extension::kSPV_INTEL_global_variable_host_access, // 187
  spvtools::Extension::kSPV_ALTERA_global_variable_fpga_decorations, // 188
  spvtools::Extension::kSPV_INTEL_global_variable_fpga_decorations, // 189
  spvtools::Extension::kSPV_INTEL_subgroup_bitcast_shuffle, // 190
  spvtools::Extension::kSPV_INTEL_subgroup_matrix_multiply_accumulate_float8, // 191
  spvtools::Extension::kSPV_INTEL_subgroup_matrix_multiply_accumulate_float4, // 192
  spvtools::Extension::kSPV_INTEL_fp_conversions, // 193
  spvtools::Extension::kSPV_INTEL_subgroup_buffer_prefetch, // 194
  spvtools::Extension::kSPV_EXT_bfloat16_arithmetic, // 195
  spvtools::Extension::kSPV_INTEL_2d_block_io, // 196
  spvtools::Extension::kSPV_INTEL_subgroup_matrix_multiply_accumulate, // 197
  spvtools::Extension::kSPV_INTEL_ternary_bitwise_function, // 198
  spvtools::Extension::kSPV_INTEL_function_variants, // 199
  spvtools::Extension::kSPV_INTEL_16bit_atomics, // 200
  spvtools::Extension::kSPV_INTEL_predicated_io, // 201
  spvtools::Extension::kSPV_INTEL_rounded_divide_sqrt, // 202
  spvtools::Extension::kSPV_INTEL_pause, // 203
  spvtools::Extension::kSPV_KHR_uniform_group_instructions, // 204
  spvtools::Extension::kSPV_INTEL_tensor_float32_conversion, // 205
  spvtools::Extension::kSPV_INTEL_masked_gather_scatter, // 206
  spvtools::Extension::kSPV_INTEL_cache_controls, // 207
  spvtools::Extension::kSPV_INTEL_maximum_registers, // 208
  spvtools::Extension::kSPV_INTEL_bindless_images, // 209
  spvtools::Extension::kSPV_VALVE_mixed_float_dot_product, // 210
  spvtools::Extension::kSPV_SAMSUNG_intrinsic, // 211
  spvtools::Extension::kSPV_KHR_no_integer_wrap_decoration, // 212
  spvtools::Extension::kSPV_NV_mesh_shader, // 213
  spvtools::Extension::kSPV_EXT_mesh_shader, // 214
  spvtools::Extension::kSPV_GOOGLE_hlsl_functionality1, // 215
  spvtools::Extension::kSPV_GOOGLE_user_type, // 216
  spvtools::Extension::kSPV_KHR_subgroup_uniform_control_flow, // 217
  spvtools::Extension::kSPV_AMD_shader_early_and_late_fragment_tests, // 218
  spvtools::Extension::kSPV_AMD_shader_early_and_late_fragment_tests, // 219
  spvtools::Extension::kSPV_EXT_shader_stencil_export, // 220
  spvtools::Extension::kSPV_KHR_maximal_reconvergence, // 221
  spvtools::Extension::kSPV_KHR_linkonce_odr, // 222
  spvtools::Extension::kSPV_KHR_storage_buffer_storage_class, // 223
  spvtools::Extension::kSPV_KHR_variable_pointers, // 224
  spvtools::Extension::kSPV_KHR_terminate_invocation, // 225
  spvtools::Extension::kSPV_KHR_relaxed_extended_instruction, // 226
  spvtools::Extension::kSPV_KHR_ray_tracing, // 227
  spvtools::Extension::kSPV_KHR_ray_query, // 228
  spvtools::Extension::kSPV_NV_ray_tracing, // 229
  spvtools::Extension::kSPV_KHR_ray_tracing, // 230
  spvtools::Extension::kSPV_KHR_ray_query, // 231
  spvtools::Extension::kSPV_NV_displacement_micromap, // 232
  spvtools::Extension::kSPV_GOOGLE_decorate_string, // 233
  spvtools::Extension::kSPV_GOOGLE_hlsl_functionality1, // 234
};

// Array of operand types, referenced by IndexRanges elsewhere.
// Contains all sequences of operand types used in the grammar.
static const spv_operand_type_t kOperandSpans[] = {
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 0
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 2
  SPV_OPERAND_TYPE_BUILT_IN, // 3
  SPV_OPERAND_TYPE_SCOPE_ID, // 4
  SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE, // 5
  SPV_OPERAND_TYPE_FP_ROUNDING_MODE, // 6
  SPV_OPERAND_TYPE_FP_FAST_MATH_MODE, // 7
  SPV_OPERAND_TYPE_LITERAL_STRING, // 8
  SPV_OPERAND_TYPE_LINKAGE_TYPE, // 9
  SPV_OPERAND_TYPE_ID, // 10
  SPV_OPERAND_TYPE_LITERAL_STRING, // 11
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 12
  SPV_OPERAND_TYPE_FP_ROUNDING_MODE, // 13
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 14
  SPV_OPERAND_TYPE_FPDENORM_MODE, // 15
  SPV_OPERAND_TYPE_LITERAL_STRING, // 16
  SPV_OPERAND_TYPE_LITERAL_STRING, // 17
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 18
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 19
  SPV_OPERAND_TYPE_FPOPERATION_MODE, // 20
  SPV_OPERAND_TYPE_LITERAL_FLOAT, // 21
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 22
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 23
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 24
  SPV_OPERAND_TYPE_ACCESS_QUALIFIER, // 25
  SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER, // 26
  SPV_OPERAND_TYPE_LITERAL_STRING, // 27
  SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER, // 28
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 29
  SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL, // 30
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 31
  SPV_OPERAND_TYPE_STORE_CACHE_CONTROL, // 32
  SPV_OPERAND_TYPE_ID, // 33
  SPV_OPERAND_TYPE_ID, // 34
  SPV_OPERAND_TYPE_ID, // 35
  SPV_OPERAND_TYPE_ID, // 36
  SPV_OPERAND_TYPE_ID, // 37
  SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS, // 38
  SPV_OPERAND_TYPE_TYPE_ID, // 39
  SPV_OPERAND_TYPE_RESULT_ID, // 40
  SPV_OPERAND_TYPE_SOURCE_LANGUAGE, // 41
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 42
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 43
  SPV_OPERAND_TYPE_OPTIONAL_LITERAL_STRING, // 44
  SPV_OPERAND_TYPE_ID, // 45
  SPV_OPERAND_TYPE_LITERAL_STRING, // 46
  SPV_OPERAND_TYPE_ID, // 47
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 48
  SPV_OPERAND_TYPE_LITERAL_STRING, // 49
  SPV_OPERAND_TYPE_RESULT_ID, // 50
  SPV_OPERAND_TYPE_LITERAL_STRING, // 51
  SPV_OPERAND_TYPE_ID, // 52
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 53
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 54
  SPV_OPERAND_TYPE_TYPE_ID, // 55
  SPV_OPERAND_TYPE_RESULT_ID, // 56
  SPV_OPERAND_TYPE_ID, // 57
  SPV_OPERAND_TYPE_EXTENSION_INSTRUCTION_NUMBER, // 58
  SPV_OPERAND_TYPE_ADDRESSING_MODEL, // 59
  SPV_OPERAND_TYPE_MEMORY_MODEL, // 60
  SPV_OPERAND_TYPE_EXECUTION_MODEL, // 61
  SPV_OPERAND_TYPE_ID, // 62
  SPV_OPERAND_TYPE_LITERAL_STRING, // 63
  SPV_OPERAND_TYPE_VARIABLE_ID, // 64
  SPV_OPERAND_TYPE_ID, // 65
  SPV_OPERAND_TYPE_EXECUTION_MODE, // 66
  SPV_OPERAND_TYPE_CAPABILITY, // 67
  SPV_OPERAND_TYPE_RESULT_ID, // 68
  SPV_OPERAND_TYPE_RESULT_ID, // 69
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 70
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 71
  SPV_OPERAND_TYPE_RESULT_ID, // 72
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 73
  SPV_OPERAND_TYPE_OPTIONAL_FPENCODING, // 74
  SPV_OPERAND_TYPE_RESULT_ID, // 75
  SPV_OPERAND_TYPE_ID, // 76
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 77
  SPV_OPERAND_TYPE_RESULT_ID, // 78
  SPV_OPERAND_TYPE_ID, // 79
  SPV_OPERAND_TYPE_DIMENSIONALITY, // 80
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 81
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 82
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 83
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 84
  SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT, // 85
  SPV_OPERAND_TYPE_OPTIONAL_ACCESS_QUALIFIER, // 86
  SPV_OPERAND_TYPE_RESULT_ID, // 87
  SPV_OPERAND_TYPE_ID, // 88
  SPV_OPERAND_TYPE_RESULT_ID, // 89
  SPV_OPERAND_TYPE_ID, // 90
  SPV_OPERAND_TYPE_ID, // 91
  SPV_OPERAND_TYPE_RESULT_ID, // 92
  SPV_OPERAND_TYPE_VARIABLE_ID, // 93
  SPV_OPERAND_TYPE_RESULT_ID, // 94
  SPV_OPERAND_TYPE_STORAGE_CLASS, // 95
  SPV_OPERAND_TYPE_ID, // 96
  SPV_OPERAND_TYPE_RESULT_ID, // 97
  SPV_OPERAND_TYPE_ID, // 98
  SPV_OPERAND_TYPE_VARIABLE_ID, // 99
  SPV_OPERAND_TYPE_RESULT_ID, // 100
  SPV_OPERAND_TYPE_ACCESS_QUALIFIER, // 101
  SPV_OPERAND_TYPE_ID, // 102
  SPV_OPERAND_TYPE_STORAGE_CLASS, // 103
  SPV_OPERAND_TYPE_TYPE_ID, // 104
  SPV_OPERAND_TYPE_RESULT_ID, // 105
  SPV_OPERAND_TYPE_TYPED_LITERAL_NUMBER, // 106
  SPV_OPERAND_TYPE_TYPE_ID, // 107
  SPV_OPERAND_TYPE_RESULT_ID, // 108
  SPV_OPERAND_TYPE_VARIABLE_ID, // 109
  SPV_OPERAND_TYPE_TYPE_ID, // 110
  SPV_OPERAND_TYPE_RESULT_ID, // 111
  SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE, // 112
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 113
  SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE, // 114
  SPV_OPERAND_TYPE_TYPE_ID, // 115
  SPV_OPERAND_TYPE_RESULT_ID, // 116
  SPV_OPERAND_TYPE_SPEC_CONSTANT_OP_NUMBER, // 117
  SPV_OPERAND_TYPE_TYPE_ID, // 118
  SPV_OPERAND_TYPE_RESULT_ID, // 119
  SPV_OPERAND_TYPE_FUNCTION_CONTROL, // 120
  SPV_OPERAND_TYPE_ID, // 121
  SPV_OPERAND_TYPE_TYPE_ID, // 122
  SPV_OPERAND_TYPE_RESULT_ID, // 123
  SPV_OPERAND_TYPE_ID, // 124
  SPV_OPERAND_TYPE_VARIABLE_ID, // 125
  SPV_OPERAND_TYPE_TYPE_ID, // 126
  SPV_OPERAND_TYPE_RESULT_ID, // 127
  SPV_OPERAND_TYPE_STORAGE_CLASS, // 128
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 129
  SPV_OPERAND_TYPE_TYPE_ID, // 130
  SPV_OPERAND_TYPE_RESULT_ID, // 131
  SPV_OPERAND_TYPE_ID, // 132
  SPV_OPERAND_TYPE_ID, // 133
  SPV_OPERAND_TYPE_ID, // 134
  SPV_OPERAND_TYPE_TYPE_ID, // 135
  SPV_OPERAND_TYPE_RESULT_ID, // 136
  SPV_OPERAND_TYPE_ID, // 137
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 138
  SPV_OPERAND_TYPE_ID, // 139
  SPV_OPERAND_TYPE_ID, // 140
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 141
  SPV_OPERAND_TYPE_ID, // 142
  SPV_OPERAND_TYPE_ID, // 143
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 144
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 145
  SPV_OPERAND_TYPE_ID, // 146
  SPV_OPERAND_TYPE_ID, // 147
  SPV_OPERAND_TYPE_ID, // 148
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 149
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 150
  SPV_OPERAND_TYPE_TYPE_ID, // 151
  SPV_OPERAND_TYPE_RESULT_ID, // 152
  SPV_OPERAND_TYPE_ID, // 153
  SPV_OPERAND_TYPE_ID, // 154
  SPV_OPERAND_TYPE_VARIABLE_ID, // 155
  SPV_OPERAND_TYPE_TYPE_ID, // 156
  SPV_OPERAND_TYPE_RESULT_ID, // 157
  SPV_OPERAND_TYPE_ID, // 158
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 159
  SPV_OPERAND_TYPE_TYPE_ID, // 160
  SPV_OPERAND_TYPE_RESULT_ID, // 161
  SPV_OPERAND_TYPE_ID, // 162
  SPV_OPERAND_TYPE_ID, // 163
  SPV_OPERAND_TYPE_DECORATION, // 164
  SPV_OPERAND_TYPE_ID, // 165
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 166
  SPV_OPERAND_TYPE_DECORATION, // 167
  SPV_OPERAND_TYPE_ID, // 168
  SPV_OPERAND_TYPE_VARIABLE_ID, // 169
  SPV_OPERAND_TYPE_ID, // 170
  SPV_OPERAND_TYPE_VARIABLE_ID_LITERAL_INTEGER, // 171
  SPV_OPERAND_TYPE_TYPE_ID, // 172
  SPV_OPERAND_TYPE_RESULT_ID, // 173
  SPV_OPERAND_TYPE_ID, // 174
  SPV_OPERAND_TYPE_ID, // 175
  SPV_OPERAND_TYPE_TYPE_ID, // 176
  SPV_OPERAND_TYPE_RESULT_ID, // 177
  SPV_OPERAND_TYPE_ID, // 178
  SPV_OPERAND_TYPE_ID, // 179
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 180
  SPV_OPERAND_TYPE_TYPE_ID, // 181
  SPV_OPERAND_TYPE_RESULT_ID, // 182
  SPV_OPERAND_TYPE_ID, // 183
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 184
  SPV_OPERAND_TYPE_TYPE_ID, // 185
  SPV_OPERAND_TYPE_RESULT_ID, // 186
  SPV_OPERAND_TYPE_ID, // 187
  SPV_OPERAND_TYPE_ID, // 188
  SPV_OPERAND_TYPE_OPTIONAL_IMAGE, // 189
  SPV_OPERAND_TYPE_TYPE_ID, // 190
  SPV_OPERAND_TYPE_RESULT_ID, // 191
  SPV_OPERAND_TYPE_ID, // 192
  SPV_OPERAND_TYPE_ID, // 193
  SPV_OPERAND_TYPE_IMAGE, // 194
  SPV_OPERAND_TYPE_TYPE_ID, // 195
  SPV_OPERAND_TYPE_RESULT_ID, // 196
  SPV_OPERAND_TYPE_ID, // 197
  SPV_OPERAND_TYPE_ID, // 198
  SPV_OPERAND_TYPE_ID, // 199
  SPV_OPERAND_TYPE_OPTIONAL_IMAGE, // 200
  SPV_OPERAND_TYPE_TYPE_ID, // 201
  SPV_OPERAND_TYPE_RESULT_ID, // 202
  SPV_OPERAND_TYPE_ID, // 203
  SPV_OPERAND_TYPE_ID, // 204
  SPV_OPERAND_TYPE_ID, // 205
  SPV_OPERAND_TYPE_IMAGE, // 206
  SPV_OPERAND_TYPE_ID, // 207
  SPV_OPERAND_TYPE_ID, // 208
  SPV_OPERAND_TYPE_ID, // 209
  SPV_OPERAND_TYPE_OPTIONAL_IMAGE, // 210
  SPV_OPERAND_TYPE_TYPE_ID, // 211
  SPV_OPERAND_TYPE_RESULT_ID, // 212
  SPV_OPERAND_TYPE_ID, // 213
  SPV_OPERAND_TYPE_STORAGE_CLASS, // 214
  SPV_OPERAND_TYPE_TYPE_ID, // 215
  SPV_OPERAND_TYPE_RESULT_ID, // 216
  SPV_OPERAND_TYPE_ID, // 217
  SPV_OPERAND_TYPE_ID, // 218
  SPV_OPERAND_TYPE_ID, // 219
  SPV_OPERAND_TYPE_ID, // 220
  SPV_OPERAND_TYPE_SCOPE_ID, // 221
  SPV_OPERAND_TYPE_SCOPE_ID, // 222
  SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID, // 223
  SPV_OPERAND_TYPE_SCOPE_ID, // 224
  SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID, // 225
  SPV_OPERAND_TYPE_TYPE_ID, // 226
  SPV_OPERAND_TYPE_RESULT_ID, // 227
  SPV_OPERAND_TYPE_ID, // 228
  SPV_OPERAND_TYPE_SCOPE_ID, // 229
  SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID, // 230
  SPV_OPERAND_TYPE_ID, // 231
  SPV_OPERAND_TYPE_SCOPE_ID, // 232
  SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID, // 233
  SPV_OPERAND_TYPE_ID, // 234
  SPV_OPERAND_TYPE_TYPE_ID, // 235
  SPV_OPERAND_TYPE_RESULT_ID, // 236
  SPV_OPERAND_TYPE_ID, // 237
  SPV_OPERAND_TYPE_SCOPE_ID, // 238
  SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID, // 239
  SPV_OPERAND_TYPE_ID, // 240
  SPV_OPERAND_TYPE_TYPE_ID, // 241
  SPV_OPERAND_TYPE_RESULT_ID, // 242
  SPV_OPERAND_TYPE_ID, // 243
  SPV_OPERAND_TYPE_SCOPE_ID, // 244
  SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID, // 245
  SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID, // 246
  SPV_OPERAND_TYPE_ID, // 247
  SPV_OPERAND_TYPE_ID, // 248
  SPV_OPERAND_TYPE_ID, // 249
  SPV_OPERAND_TYPE_ID, // 250
  SPV_OPERAND_TYPE_LOOP_CONTROL, // 251
  SPV_OPERAND_TYPE_ID, // 252
  SPV_OPERAND_TYPE_SELECTION_CONTROL, // 253
  SPV_OPERAND_TYPE_ID, // 254
  SPV_OPERAND_TYPE_ID, // 255
  SPV_OPERAND_TYPE_ID, // 256
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 257
  SPV_OPERAND_TYPE_ID, // 258
  SPV_OPERAND_TYPE_ID, // 259
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER_ID, // 260
  SPV_OPERAND_TYPE_ID, // 261
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 262
  SPV_OPERAND_TYPE_TYPE_ID, // 263
  SPV_OPERAND_TYPE_RESULT_ID, // 264
  SPV_OPERAND_TYPE_SCOPE_ID, // 265
  SPV_OPERAND_TYPE_ID, // 266
  SPV_OPERAND_TYPE_ID, // 267
  SPV_OPERAND_TYPE_ID, // 268
  SPV_OPERAND_TYPE_ID, // 269
  SPV_OPERAND_TYPE_ID, // 270
  SPV_OPERAND_TYPE_SCOPE_ID, // 271
  SPV_OPERAND_TYPE_ID, // 272
  SPV_OPERAND_TYPE_ID, // 273
  SPV_OPERAND_TYPE_TYPE_ID, // 274
  SPV_OPERAND_TYPE_RESULT_ID, // 275
  SPV_OPERAND_TYPE_SCOPE_ID, // 276
  SPV_OPERAND_TYPE_ID, // 277
  SPV_OPERAND_TYPE_TYPE_ID, // 278
  SPV_OPERAND_TYPE_RESULT_ID, // 279
  SPV_OPERAND_TYPE_SCOPE_ID, // 280
  SPV_OPERAND_TYPE_ID, // 281
  SPV_OPERAND_TYPE_ID, // 282
  SPV_OPERAND_TYPE_TYPE_ID, // 283
  SPV_OPERAND_TYPE_RESULT_ID, // 284
  SPV_OPERAND_TYPE_SCOPE_ID, // 285
  SPV_OPERAND_TYPE_GROUP_OPERATION, // 286
  SPV_OPERAND_TYPE_ID, // 287
  SPV_OPERAND_TYPE_TYPE_ID, // 288
  SPV_OPERAND_TYPE_RESULT_ID, // 289
  SPV_OPERAND_TYPE_ID, // 290
  SPV_OPERAND_TYPE_ID, // 291
  SPV_OPERAND_TYPE_ID, // 292
  SPV_OPERAND_TYPE_ID, // 293
  SPV_OPERAND_TYPE_ID, // 294
  SPV_OPERAND_TYPE_ID, // 295
  SPV_OPERAND_TYPE_ID, // 296
  SPV_OPERAND_TYPE_ID, // 297
  SPV_OPERAND_TYPE_ID, // 298
  SPV_OPERAND_TYPE_ID, // 299
  SPV_OPERAND_TYPE_TYPE_ID, // 300
  SPV_OPERAND_TYPE_RESULT_ID, // 301
  SPV_OPERAND_TYPE_SCOPE_ID, // 302
  SPV_OPERAND_TYPE_ID, // 303
  SPV_OPERAND_TYPE_ID, // 304
  SPV_OPERAND_TYPE_ID, // 305
  SPV_OPERAND_TYPE_ID, // 306
  SPV_OPERAND_TYPE_SCOPE_ID, // 307
  SPV_OPERAND_TYPE_ID, // 308
  SPV_OPERAND_TYPE_ID, // 309
  SPV_OPERAND_TYPE_ID, // 310
  SPV_OPERAND_TYPE_ID, // 311
  SPV_OPERAND_TYPE_TYPE_ID, // 312
  SPV_OPERAND_TYPE_RESULT_ID, // 313
  SPV_OPERAND_TYPE_ID, // 314
  SPV_OPERAND_TYPE_ID, // 315
  SPV_OPERAND_TYPE_ID, // 316
  SPV_OPERAND_TYPE_ID, // 317
  SPV_OPERAND_TYPE_ID, // 318
  SPV_OPERAND_TYPE_ID, // 319
  SPV_OPERAND_TYPE_ID, // 320
  SPV_OPERAND_TYPE_ID, // 321
  SPV_OPERAND_TYPE_ID, // 322
  SPV_OPERAND_TYPE_ID, // 323
  SPV_OPERAND_TYPE_VARIABLE_ID, // 324
  SPV_OPERAND_TYPE_TYPE_ID, // 325
  SPV_OPERAND_TYPE_RESULT_ID, // 326
  SPV_OPERAND_TYPE_ID, // 327
  SPV_OPERAND_TYPE_ID, // 328
  SPV_OPERAND_TYPE_ID, // 329
  SPV_OPERAND_TYPE_ID, // 330
  SPV_OPERAND_TYPE_ID, // 331
  SPV_OPERAND_TYPE_ID, // 332
  SPV_OPERAND_TYPE_SCOPE_ID, // 333
  SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID, // 334
  SPV_OPERAND_TYPE_TYPE_ID, // 335
  SPV_OPERAND_TYPE_RESULT_ID, // 336
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 337
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 338
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 339
  SPV_OPERAND_TYPE_TYPE_ID, // 340
  SPV_OPERAND_TYPE_RESULT_ID, // 341
  SPV_OPERAND_TYPE_SCOPE_ID, // 342
  SPV_OPERAND_TYPE_TYPE_ID, // 343
  SPV_OPERAND_TYPE_RESULT_ID, // 344
  SPV_OPERAND_TYPE_SCOPE_ID, // 345
  SPV_OPERAND_TYPE_GROUP_OPERATION, // 346
  SPV_OPERAND_TYPE_ID, // 347
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 348
  SPV_OPERAND_TYPE_TYPE_ID, // 349
  SPV_OPERAND_TYPE_RESULT_ID, // 350
  SPV_OPERAND_TYPE_ID, // 351
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 352
  SPV_OPERAND_TYPE_TYPE_ID, // 353
  SPV_OPERAND_TYPE_RESULT_ID, // 354
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 355
  SPV_OPERAND_TYPE_RESULT_ID, // 356
  SPV_OPERAND_TYPE_ID, // 357
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 358
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 359
  SPV_OPERAND_TYPE_TYPE_ID, // 360
  SPV_OPERAND_TYPE_RESULT_ID, // 361
  SPV_OPERAND_TYPE_ID, // 362
  SPV_OPERAND_TYPE_ID, // 363
  SPV_OPERAND_TYPE_OPTIONAL_TENSOR_OPERANDS, // 364
  SPV_OPERAND_TYPE_ID, // 365
  SPV_OPERAND_TYPE_ID, // 366
  SPV_OPERAND_TYPE_ID, // 367
  SPV_OPERAND_TYPE_OPTIONAL_TENSOR_OPERANDS, // 368
  SPV_OPERAND_TYPE_TYPE_ID, // 369
  SPV_OPERAND_TYPE_RESULT_ID, // 370
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 371
  SPV_OPERAND_TYPE_ID, // 372
  SPV_OPERAND_TYPE_LITERAL_STRING, // 373
  SPV_OPERAND_TYPE_VARIABLE_ID, // 374
  SPV_OPERAND_TYPE_ID, // 375
  SPV_OPERAND_TYPE_ID, // 376
  SPV_OPERAND_TYPE_VARIABLE_ID, // 377
  SPV_OPERAND_TYPE_RESULT_ID, // 378
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 379
  SPV_OPERAND_TYPE_VARIABLE_ID, // 380
  SPV_OPERAND_TYPE_RESULT_ID, // 381
  SPV_OPERAND_TYPE_STORAGE_CLASS, // 382
  SPV_OPERAND_TYPE_TYPE_ID, // 383
  SPV_OPERAND_TYPE_RESULT_ID, // 384
  SPV_OPERAND_TYPE_STORAGE_CLASS, // 385
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 386
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 387
  SPV_OPERAND_TYPE_TYPE_ID, // 388
  SPV_OPERAND_TYPE_RESULT_ID, // 389
  SPV_OPERAND_TYPE_ID, // 390
  SPV_OPERAND_TYPE_ID, // 391
  SPV_OPERAND_TYPE_ID, // 392
  SPV_OPERAND_TYPE_VARIABLE_ID, // 393
  SPV_OPERAND_TYPE_TYPE_ID, // 394
  SPV_OPERAND_TYPE_RESULT_ID, // 395
  SPV_OPERAND_TYPE_ID, // 396
  SPV_OPERAND_TYPE_ID, // 397
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 398
  SPV_OPERAND_TYPE_ID, // 399
  SPV_OPERAND_TYPE_ID, // 400
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 401
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 402
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 403
  SPV_OPERAND_TYPE_TYPE_ID, // 404
  SPV_OPERAND_TYPE_RESULT_ID, // 405
  SPV_OPERAND_TYPE_SCOPE_ID, // 406
  SPV_OPERAND_TYPE_ID, // 407
  SPV_OPERAND_TYPE_ID, // 408
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 409
  SPV_OPERAND_TYPE_TYPE_ID, // 410
  SPV_OPERAND_TYPE_RESULT_ID, // 411
  SPV_OPERAND_TYPE_ID, // 412
  SPV_OPERAND_TYPE_EXTENSION_INSTRUCTION_NUMBER, // 413
  SPV_OPERAND_TYPE_VARIABLE_ID, // 414
  SPV_OPERAND_TYPE_TYPE_ID, // 415
  SPV_OPERAND_TYPE_RESULT_ID, // 416
  SPV_OPERAND_TYPE_ID, // 417
  SPV_OPERAND_TYPE_ID, // 418
  SPV_OPERAND_TYPE_ID, // 419
  SPV_OPERAND_TYPE_ID, // 420
  SPV_OPERAND_TYPE_ID, // 421
  SPV_OPERAND_TYPE_ID, // 422
  SPV_OPERAND_TYPE_ID, // 423
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 424
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 425
  SPV_OPERAND_TYPE_ID, // 426
  SPV_OPERAND_TYPE_ID, // 427
  SPV_OPERAND_TYPE_ID, // 428
  SPV_OPERAND_TYPE_ID, // 429
  SPV_OPERAND_TYPE_ID, // 430
  SPV_OPERAND_TYPE_ID, // 431
  SPV_OPERAND_TYPE_ID, // 432
  SPV_OPERAND_TYPE_ID, // 433
  SPV_OPERAND_TYPE_ID, // 434
  SPV_OPERAND_TYPE_ID, // 435
  SPV_OPERAND_TYPE_ID, // 436
  SPV_OPERAND_TYPE_TYPE_ID, // 437
  SPV_OPERAND_TYPE_RESULT_ID, // 438
  SPV_OPERAND_TYPE_ID, // 439
  SPV_OPERAND_TYPE_ID, // 440
  SPV_OPERAND_TYPE_OPTIONAL_PACKED_VECTOR_FORMAT, // 441
  SPV_OPERAND_TYPE_TYPE_ID, // 442
  SPV_OPERAND_TYPE_RESULT_ID, // 443
  SPV_OPERAND_TYPE_ID, // 444
  SPV_OPERAND_TYPE_ID, // 445
  SPV_OPERAND_TYPE_ID, // 446
  SPV_OPERAND_TYPE_OPTIONAL_PACKED_VECTOR_FORMAT, // 447
  SPV_OPERAND_TYPE_RESULT_ID, // 448
  SPV_OPERAND_TYPE_ID, // 449
  SPV_OPERAND_TYPE_SCOPE_ID, // 450
  SPV_OPERAND_TYPE_ID, // 451
  SPV_OPERAND_TYPE_ID, // 452
  SPV_OPERAND_TYPE_ID, // 453
  SPV_OPERAND_TYPE_TYPE_ID, // 454
  SPV_OPERAND_TYPE_RESULT_ID, // 455
  SPV_OPERAND_TYPE_ID, // 456
  SPV_OPERAND_TYPE_ID, // 457
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 458
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 459
  SPV_OPERAND_TYPE_ID, // 460
  SPV_OPERAND_TYPE_ID, // 461
  SPV_OPERAND_TYPE_ID, // 462
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 463
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 464
  SPV_OPERAND_TYPE_TYPE_ID, // 465
  SPV_OPERAND_TYPE_RESULT_ID, // 466
  SPV_OPERAND_TYPE_ID, // 467
  SPV_OPERAND_TYPE_ID, // 468
  SPV_OPERAND_TYPE_ID, // 469
  SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS, // 470
  SPV_OPERAND_TYPE_ID, // 471
  SPV_OPERAND_TYPE_ID, // 472
  SPV_OPERAND_TYPE_ID, // 473
  SPV_OPERAND_TYPE_ID, // 474
  SPV_OPERAND_TYPE_ID, // 475
  SPV_OPERAND_TYPE_ID, // 476
  SPV_OPERAND_TYPE_ID, // 477
  SPV_OPERAND_TYPE_ID, // 478
  SPV_OPERAND_TYPE_TYPE_ID, // 479
  SPV_OPERAND_TYPE_RESULT_ID, // 480
  SPV_OPERAND_TYPE_ID, // 481
  SPV_OPERAND_TYPE_ID, // 482
  SPV_OPERAND_TYPE_ID, // 483
  SPV_OPERAND_TYPE_ACCESS_SHAPE, // 484
  SPV_OPERAND_TYPE_ID, // 485
  SPV_OPERAND_TYPE_ID, // 486
  SPV_OPERAND_TYPE_ACCESS_SHAPE, // 487
  SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT, // 488
  SPV_OPERAND_TYPE_ID, // 489
  SPV_OPERAND_TYPE_ID, // 490
  SPV_OPERAND_TYPE_TYPE_ID, // 491
  SPV_OPERAND_TYPE_RESULT_ID, // 492
  SPV_OPERAND_TYPE_ID, // 493
  SPV_OPERAND_TYPE_ID, // 494
  SPV_OPERAND_TYPE_ID, // 495
  SPV_OPERAND_TYPE_ID, // 496
  SPV_OPERAND_TYPE_OPTIONAL_IMAGE, // 497
  SPV_OPERAND_TYPE_TYPE_ID, // 498
  SPV_OPERAND_TYPE_RESULT_ID, // 499
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 500
  SPV_OPERAND_TYPE_ID, // 501
  SPV_OPERAND_TYPE_ID, // 502
  SPV_OPERAND_TYPE_ID, // 503
  SPV_OPERAND_TYPE_ID, // 504
  SPV_OPERAND_TYPE_ID, // 505
  SPV_OPERAND_TYPE_ID, // 506
  SPV_OPERAND_TYPE_ID, // 507
  SPV_OPERAND_TYPE_ID, // 508
  SPV_OPERAND_TYPE_ID, // 509
  SPV_OPERAND_TYPE_ID, // 510
  SPV_OPERAND_TYPE_ID, // 511
  SPV_OPERAND_TYPE_ID, // 512
  SPV_OPERAND_TYPE_ID, // 513
  SPV_OPERAND_TYPE_ID, // 514
  SPV_OPERAND_TYPE_ID, // 515
  SPV_OPERAND_TYPE_ID, // 516
  SPV_OPERAND_TYPE_ID, // 517
  SPV_OPERAND_TYPE_ID, // 518
  SPV_OPERAND_TYPE_ID, // 519
  SPV_OPERAND_TYPE_ID, // 520
  SPV_OPERAND_TYPE_ID, // 521
  SPV_OPERAND_TYPE_ID, // 522
  SPV_OPERAND_TYPE_ID, // 523
  SPV_OPERAND_TYPE_ID, // 524
  SPV_OPERAND_TYPE_ID, // 525
  SPV_OPERAND_TYPE_ID, // 526
  SPV_OPERAND_TYPE_ID, // 527
  SPV_OPERAND_TYPE_ID, // 528
  SPV_OPERAND_TYPE_ID, // 529
  SPV_OPERAND_TYPE_ID, // 530
  SPV_OPERAND_TYPE_ID, // 531
  SPV_OPERAND_TYPE_ID, // 532
  SPV_OPERAND_TYPE_ID, // 533
  SPV_OPERAND_TYPE_ID, // 534
  SPV_OPERAND_TYPE_ID, // 535
  SPV_OPERAND_TYPE_ID, // 536
  SPV_OPERAND_TYPE_ID, // 537
  SPV_OPERAND_TYPE_ID, // 538
  SPV_OPERAND_TYPE_ID, // 539
  SPV_OPERAND_TYPE_ID, // 540
  SPV_OPERAND_TYPE_ID, // 541
  SPV_OPERAND_TYPE_ID, // 542
  SPV_OPERAND_TYPE_ID, // 543
  SPV_OPERAND_TYPE_ID, // 544
  SPV_OPERAND_TYPE_ID, // 545
  SPV_OPERAND_TYPE_ID, // 546
  SPV_OPERAND_TYPE_ID, // 547
  SPV_OPERAND_TYPE_ID, // 548
  SPV_OPERAND_TYPE_ID, // 549
  SPV_OPERAND_TYPE_ID, // 550
  SPV_OPERAND_TYPE_ID, // 551
  SPV_OPERAND_TYPE_ID, // 552
  SPV_OPERAND_TYPE_ID, // 553
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 554
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 555
  SPV_OPERAND_TYPE_TYPE_ID, // 556
  SPV_OPERAND_TYPE_RESULT_ID, // 557
  SPV_OPERAND_TYPE_ID, // 558
  SPV_OPERAND_TYPE_ID, // 559
  SPV_OPERAND_TYPE_ID, // 560
  SPV_OPERAND_TYPE_ID, // 561
  SPV_OPERAND_TYPE_ID, // 562
  SPV_OPERAND_TYPE_ID, // 563
  SPV_OPERAND_TYPE_ID, // 564
  SPV_OPERAND_TYPE_ID, // 565
  SPV_OPERAND_TYPE_ID, // 566
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 567
  SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS, // 568
  SPV_OPERAND_TYPE_ID, // 569
  SPV_OPERAND_TYPE_ID, // 570
  SPV_OPERAND_TYPE_ID, // 571
  SPV_OPERAND_TYPE_ID, // 572
  SPV_OPERAND_TYPE_ID, // 573
  SPV_OPERAND_TYPE_ID, // 574
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 575
  SPV_OPERAND_TYPE_TYPE_ID, // 576
  SPV_OPERAND_TYPE_RESULT_ID, // 577
  SPV_OPERAND_TYPE_ID, // 578
  SPV_OPERAND_TYPE_ID, // 579
  SPV_OPERAND_TYPE_ID, // 580
  SPV_OPERAND_TYPE_ID, // 581
  SPV_OPERAND_TYPE_ID, // 582
  SPV_OPERAND_TYPE_ID, // 583
  SPV_OPERAND_TYPE_ID, // 584
  SPV_OPERAND_TYPE_ID, // 585
  SPV_OPERAND_TYPE_ID, // 586
  SPV_OPERAND_TYPE_ID, // 587
  SPV_OPERAND_TYPE_ID, // 588
  SPV_OPERAND_TYPE_ID, // 589
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 590
  SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS, // 591
  SPV_OPERAND_TYPE_ID, // 592
  SPV_OPERAND_TYPE_ID, // 593
  SPV_OPERAND_TYPE_ID, // 594
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 595
  SPV_OPERAND_TYPE_TYPE_ID, // 596
  SPV_OPERAND_TYPE_RESULT_ID, // 597
  SPV_OPERAND_TYPE_ID, // 598
  SPV_OPERAND_TYPE_ID, // 599
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 600
  SPV_OPERAND_TYPE_ID, // 601
  SPV_OPERAND_TYPE_ID, // 602
  SPV_OPERAND_TYPE_ID, // 603
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 604
  SPV_OPERAND_TYPE_ID, // 605
  SPV_OPERAND_TYPE_ID, // 606
  SPV_OPERAND_TYPE_ID, // 607
  SPV_OPERAND_TYPE_ID, // 608
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 609
  SPV_OPERAND_TYPE_ID, // 610
  SPV_OPERAND_TYPE_ID, // 611
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 612
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 613
  SPV_OPERAND_TYPE_ID, // 614
  SPV_OPERAND_TYPE_ID, // 615
  SPV_OPERAND_TYPE_ID, // 616
  SPV_OPERAND_TYPE_ID, // 617
  SPV_OPERAND_TYPE_ID, // 618
  SPV_OPERAND_TYPE_ID, // 619
  SPV_OPERAND_TYPE_ID, // 620
  SPV_OPERAND_TYPE_ID, // 621
  SPV_OPERAND_TYPE_ID, // 622
  SPV_OPERAND_TYPE_ID, // 623
  SPV_OPERAND_TYPE_ID, // 624
  SPV_OPERAND_TYPE_ID, // 625
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 626
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 627
  SPV_OPERAND_TYPE_ID, // 628
  SPV_OPERAND_TYPE_ID, // 629
  SPV_OPERAND_TYPE_ID, // 630
  SPV_OPERAND_TYPE_ID, // 631
  SPV_OPERAND_TYPE_ID, // 632
  SPV_OPERAND_TYPE_ID, // 633
  SPV_OPERAND_TYPE_ID, // 634
  SPV_OPERAND_TYPE_ID, // 635
  SPV_OPERAND_TYPE_ID, // 636
  SPV_OPERAND_TYPE_ID, // 637
  SPV_OPERAND_TYPE_ID, // 638
  SPV_OPERAND_TYPE_ID, // 639
  SPV_OPERAND_TYPE_ID, // 640
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 641
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 642
  SPV_OPERAND_TYPE_RESULT_ID, // 643
  SPV_OPERAND_TYPE_ID, // 644
  SPV_OPERAND_TYPE_SCOPE_ID, // 645
  SPV_OPERAND_TYPE_ID, // 646
  SPV_OPERAND_TYPE_ID, // 647
  SPV_OPERAND_TYPE_TYPE_ID, // 648
  SPV_OPERAND_TYPE_RESULT_ID, // 649
  SPV_OPERAND_TYPE_ID, // 650
  SPV_OPERAND_TYPE_ID, // 651
  SPV_OPERAND_TYPE_ID, // 652
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 653
  SPV_OPERAND_TYPE_ID, // 654
  SPV_OPERAND_TYPE_ID, // 655
  SPV_OPERAND_TYPE_ID, // 656
  SPV_OPERAND_TYPE_ID, // 657
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 658
  SPV_OPERAND_TYPE_TYPE_ID, // 659
  SPV_OPERAND_TYPE_RESULT_ID, // 660
  SPV_OPERAND_TYPE_ID, // 661
  SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE, // 662
  SPV_OPERAND_TYPE_ID, // 663
  SPV_OPERAND_TYPE_TYPE_ID, // 664
  SPV_OPERAND_TYPE_RESULT_ID, // 665
  SPV_OPERAND_TYPE_ID, // 666
  SPV_OPERAND_TYPE_ID, // 667
  SPV_OPERAND_TYPE_ID, // 668
  SPV_OPERAND_TYPE_MEMORY_ACCESS, // 669
  SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS, // 670
  SPV_OPERAND_TYPE_ID, // 671
  SPV_OPERAND_TYPE_ID, // 672
  SPV_OPERAND_TYPE_ID, // 673
  SPV_OPERAND_TYPE_MEMORY_ACCESS, // 674
  SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS, // 675
  SPV_OPERAND_TYPE_RESULT_ID, // 676
  SPV_OPERAND_TYPE_ID, // 677
  SPV_OPERAND_TYPE_ID, // 678
  SPV_OPERAND_TYPE_VARIABLE_ID, // 679
  SPV_OPERAND_TYPE_RESULT_ID, // 680
  SPV_OPERAND_TYPE_ID, // 681
  SPV_OPERAND_TYPE_ID, // 682
  SPV_OPERAND_TYPE_ID, // 683
  SPV_OPERAND_TYPE_ID, // 684
  SPV_OPERAND_TYPE_TYPE_ID, // 685
  SPV_OPERAND_TYPE_RESULT_ID, // 686
  SPV_OPERAND_TYPE_ID, // 687
  SPV_OPERAND_TYPE_ID, // 688
  SPV_OPERAND_TYPE_ID, // 689
  SPV_OPERAND_TYPE_ID, // 690
  SPV_OPERAND_TYPE_OPTIONAL_RAW_ACCESS_CHAIN_OPERANDS, // 691
  SPV_OPERAND_TYPE_TYPE_ID, // 692
  SPV_OPERAND_TYPE_RESULT_ID, // 693
  SPV_OPERAND_TYPE_ID, // 694
  SPV_OPERAND_TYPE_ID, // 695
  SPV_OPERAND_TYPE_ID, // 696
  SPV_OPERAND_TYPE_ID, // 697
  SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS, // 698
  SPV_OPERAND_TYPE_ID, // 699
  SPV_OPERAND_TYPE_ID, // 700
  SPV_OPERAND_TYPE_ID, // 701
  SPV_OPERAND_TYPE_ID, // 702
  SPV_OPERAND_TYPE_ID, // 703
  SPV_OPERAND_TYPE_TYPE_ID, // 704
  SPV_OPERAND_TYPE_RESULT_ID, // 705
  SPV_OPERAND_TYPE_ID, // 706
  SPV_OPERAND_TYPE_ID, // 707
  SPV_OPERAND_TYPE_LITERAL_STRING, // 708
  SPV_OPERAND_TYPE_LITERAL_STRING, // 709
  SPV_OPERAND_TYPE_TYPE_ID, // 710
  SPV_OPERAND_TYPE_RESULT_ID, // 711
  SPV_OPERAND_TYPE_ID, // 712
  SPV_OPERAND_TYPE_ID, // 713
  SPV_OPERAND_TYPE_ID, // 714
  SPV_OPERAND_TYPE_ID, // 715
  SPV_OPERAND_TYPE_ID, // 716
  SPV_OPERAND_TYPE_ID, // 717
  SPV_OPERAND_TYPE_ID, // 718
  SPV_OPERAND_TYPE_TYPE_ID, // 719
  SPV_OPERAND_TYPE_RESULT_ID, // 720
  SPV_OPERAND_TYPE_ID, // 721
  SPV_OPERAND_TYPE_ID, // 722
  SPV_OPERAND_TYPE_ID, // 723
  SPV_OPERAND_TYPE_ID, // 724
  SPV_OPERAND_TYPE_ID, // 725
  SPV_OPERAND_TYPE_ID, // 726
  SPV_OPERAND_TYPE_ID, // 727
  SPV_OPERAND_TYPE_ID, // 728
  SPV_OPERAND_TYPE_TYPE_ID, // 729
  SPV_OPERAND_TYPE_RESULT_ID, // 730
  SPV_OPERAND_TYPE_ID, // 731
  SPV_OPERAND_TYPE_ID, // 732
  SPV_OPERAND_TYPE_ID, // 733
  SPV_OPERAND_TYPE_ID, // 734
  SPV_OPERAND_TYPE_ID, // 735
  SPV_OPERAND_TYPE_ID, // 736
  SPV_OPERAND_TYPE_ID, // 737
  SPV_OPERAND_TYPE_ID, // 738
  SPV_OPERAND_TYPE_ID, // 739
  SPV_OPERAND_TYPE_ID, // 740
  SPV_OPERAND_TYPE_ID, // 741
  SPV_OPERAND_TYPE_TYPE_ID, // 742
  SPV_OPERAND_TYPE_RESULT_ID, // 743
  SPV_OPERAND_TYPE_ID, // 744
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 745
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 746
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 747
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 748
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 749
  SPV_OPERAND_TYPE_TYPE_ID, // 750
  SPV_OPERAND_TYPE_RESULT_ID, // 751
  SPV_OPERAND_TYPE_ID, // 752
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 753
  SPV_OPERAND_TYPE_ID, // 754
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 755
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 756
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 757
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 758
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 759
  SPV_OPERAND_TYPE_TYPE_ID, // 760
  SPV_OPERAND_TYPE_RESULT_ID, // 761
  SPV_OPERAND_TYPE_ID, // 762
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 763
  SPV_OPERAND_TYPE_ID, // 764
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 765
  SPV_OPERAND_TYPE_VARIABLE_ID, // 766
  SPV_OPERAND_TYPE_TYPE_ID, // 767
  SPV_OPERAND_TYPE_RESULT_ID, // 768
  SPV_OPERAND_TYPE_ID, // 769
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 770
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 771
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 772
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 773
  SPV_OPERAND_TYPE_TYPE_ID, // 774
  SPV_OPERAND_TYPE_RESULT_ID, // 775
  SPV_OPERAND_TYPE_ID, // 776
  SPV_OPERAND_TYPE_ID, // 777
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 778
  SPV_OPERAND_TYPE_ID, // 779
  SPV_OPERAND_TYPE_ID, // 780
  SPV_OPERAND_TYPE_ID, // 781
  SPV_OPERAND_TYPE_ID, // 782
  SPV_OPERAND_TYPE_ID, // 783
  SPV_OPERAND_TYPE_ID, // 784
  SPV_OPERAND_TYPE_ID, // 785
  SPV_OPERAND_TYPE_ID, // 786
  SPV_OPERAND_TYPE_ID, // 787
  SPV_OPERAND_TYPE_ID, // 788
  SPV_OPERAND_TYPE_ID, // 789
  SPV_OPERAND_TYPE_ID, // 790
  SPV_OPERAND_TYPE_ID, // 791
  SPV_OPERAND_TYPE_ID, // 792
  SPV_OPERAND_TYPE_ID, // 793
  SPV_OPERAND_TYPE_ID, // 794
  SPV_OPERAND_TYPE_ID, // 795
  SPV_OPERAND_TYPE_ID, // 796
  SPV_OPERAND_TYPE_ID, // 797
  SPV_OPERAND_TYPE_TYPE_ID, // 798
  SPV_OPERAND_TYPE_RESULT_ID, // 799
  SPV_OPERAND_TYPE_ID, // 800
  SPV_OPERAND_TYPE_ID, // 801
  SPV_OPERAND_TYPE_ID, // 802
  SPV_OPERAND_TYPE_ID, // 803
  SPV_OPERAND_TYPE_OPTIONAL_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS, // 804
  SPV_OPERAND_TYPE_ID, // 805
  SPV_OPERAND_TYPE_EXECUTION_MODEL, // 806
  SPV_OPERAND_TYPE_ID, // 807
  SPV_OPERAND_TYPE_LITERAL_STRING, // 808
  SPV_OPERAND_TYPE_VARIABLE_ID, // 809
  SPV_OPERAND_TYPE_ID, // 810
  SPV_OPERAND_TYPE_CAPABILITY, // 811
  SPV_OPERAND_TYPE_TYPE_ID, // 812
  SPV_OPERAND_TYPE_RESULT_ID, // 813
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 814
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 815
  SPV_OPERAND_TYPE_TYPE_ID, // 816
  SPV_OPERAND_TYPE_RESULT_ID, // 817
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 818
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 819
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 820
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 821
  SPV_OPERAND_TYPE_TYPE_ID, // 822
  SPV_OPERAND_TYPE_RESULT_ID, // 823
  SPV_OPERAND_TYPE_VARIABLE_CAPABILITY, // 824
  SPV_OPERAND_TYPE_TYPE_ID, // 825
  SPV_OPERAND_TYPE_RESULT_ID, // 826
  SPV_OPERAND_TYPE_ID, // 827
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 828
  SPV_OPERAND_TYPE_ID, // 829
  SPV_OPERAND_TYPE_ID, // 830
  SPV_OPERAND_TYPE_ID, // 831
  SPV_OPERAND_TYPE_ID, // 832
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 833
  SPV_OPERAND_TYPE_ID, // 834
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 835
  SPV_OPERAND_TYPE_VARIABLE_ID, // 836
  SPV_OPERAND_TYPE_ID, // 837
  SPV_OPERAND_TYPE_ID, // 838
  SPV_OPERAND_TYPE_ID, // 839
  SPV_OPERAND_TYPE_ID, // 840
  SPV_OPERAND_TYPE_ID, // 841
  SPV_OPERAND_TYPE_ID, // 842
  SPV_OPERAND_TYPE_ID, // 843
  SPV_OPERAND_TYPE_ID, // 844
  SPV_OPERAND_TYPE_ID, // 845
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 846
  SPV_OPERAND_TYPE_ID, // 847
  SPV_OPERAND_TYPE_ID, // 848
  SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING, // 849
  SPV_OPERAND_TYPE_ID, // 850
  SPV_OPERAND_TYPE_STORAGE_CLASS, // 851
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 852
  SPV_OPERAND_TYPE_ID, // 853
  SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER, // 854
  SPV_OPERAND_TYPE_ID, // 855
  SPV_OPERAND_TYPE_ID, // 856
  SPV_OPERAND_TYPE_ID, // 857
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 858
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 859
  SPV_OPERAND_TYPE_ID, // 860
  SPV_OPERAND_TYPE_ID, // 861
  SPV_OPERAND_TYPE_ID, // 862
  SPV_OPERAND_TYPE_ID, // 863
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 864
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 865
  SPV_OPERAND_TYPE_ID, // 866
  SPV_OPERAND_TYPE_ID, // 867
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 868
  SPV_OPERAND_TYPE_VARIABLE_ID, // 869
  SPV_OPERAND_TYPE_ID, // 870
  SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE, // 871
  SPV_OPERAND_TYPE_ID, // 872
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 873
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 874
  SPV_OPERAND_TYPE_ID, // 875
  SPV_OPERAND_TYPE_ID, // 876
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 877
  SPV_OPERAND_TYPE_VARIABLE_ID, // 878
  SPV_OPERAND_TYPE_ID, // 879
  SPV_OPERAND_TYPE_ID, // 880
  SPV_OPERAND_TYPE_ID, // 881
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 882
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 883
  SPV_OPERAND_TYPE_ID, // 884
  SPV_OPERAND_TYPE_ID, // 885
  SPV_OPERAND_TYPE_ID, // 886
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 887
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 888
  SPV_OPERAND_TYPE_ID, // 889
  SPV_OPERAND_TYPE_ID, // 890
  SPV_OPERAND_TYPE_ID, // 891
  SPV_OPERAND_TYPE_ID, // 892
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 893
  SPV_OPERAND_TYPE_ID, // 894
  SPV_OPERAND_TYPE_ID, // 895
  SPV_OPERAND_TYPE_ID, // 896
  SPV_OPERAND_TYPE_ID, // 897
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 898
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 899
  SPV_OPERAND_TYPE_ID, // 900
  SPV_OPERAND_TYPE_ID, // 901
  SPV_OPERAND_TYPE_ID, // 902
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 903
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 904
  SPV_OPERAND_TYPE_ID, // 905
  SPV_OPERAND_TYPE_ID, // 906
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 907
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 908
  SPV_OPERAND_TYPE_VARIABLE_ID, // 909
  SPV_OPERAND_TYPE_ID, // 910
  SPV_OPERAND_TYPE_ID, // 911
  SPV_OPERAND_TYPE_ID, // 912
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 913
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 914
  SPV_OPERAND_TYPE_ID, // 915
  SPV_OPERAND_TYPE_ID, // 916
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 917
  SPV_OPERAND_TYPE_ID, // 918
  SPV_OPERAND_TYPE_ID, // 919
  SPV_OPERAND_TYPE_ID, // 920
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 921
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 922
  SPV_OPERAND_TYPE_ID, // 923
  SPV_OPERAND_TYPE_ID, // 924
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 925
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 926
  SPV_OPERAND_TYPE_ID, // 927
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 928
  SPV_OPERAND_TYPE_ID, // 929
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 930
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 931
  SPV_OPERAND_TYPE_ID, // 932
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 933
  SPV_OPERAND_TYPE_ID, // 934
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 935
  SPV_OPERAND_TYPE_ID, // 936
  SPV_OPERAND_TYPE_ID, // 937
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 938
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 939
  SPV_OPERAND_TYPE_ID, // 940
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 941
  SPV_OPERAND_TYPE_ID, // 942
  SPV_OPERAND_TYPE_ID, // 943
  SPV_OPERAND_TYPE_ID, // 944
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 945
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 946
  SPV_OPERAND_TYPE_ID, // 947
  SPV_OPERAND_TYPE_OPTIONAL_LITERAL_INTEGER, // 948
  SPV_OPERAND_TYPE_DEBUG_OPERATION, // 949
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 950
  SPV_OPERAND_TYPE_ID, // 951
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 952
  SPV_OPERAND_TYPE_ID, // 953
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 954
  SPV_OPERAND_TYPE_ID, // 955
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 956
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 957
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 958
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 959
  SPV_OPERAND_TYPE_ID, // 960
  SPV_OPERAND_TYPE_ID, // 961
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 962
  SPV_OPERAND_TYPE_ID, // 963
  SPV_OPERAND_TYPE_ID, // 964
  SPV_OPERAND_TYPE_ID, // 965
  SPV_OPERAND_TYPE_ID, // 966
  SPV_OPERAND_TYPE_ID, // 967
  SPV_OPERAND_TYPE_ID, // 968
  SPV_OPERAND_TYPE_ID, // 969
  SPV_OPERAND_TYPE_ID, // 970
  SPV_OPERAND_TYPE_VARIABLE_ID, // 971
  SPV_OPERAND_TYPE_ID, // 972
  SPV_OPERAND_TYPE_ID, // 973
  SPV_OPERAND_TYPE_ID, // 974
  SPV_OPERAND_TYPE_ID, // 975
  SPV_OPERAND_TYPE_ID, // 976
  SPV_OPERAND_TYPE_ID, // 977
  SPV_OPERAND_TYPE_ID, // 978
  SPV_OPERAND_TYPE_ID, // 979
  SPV_OPERAND_TYPE_ID, // 980
  SPV_OPERAND_TYPE_VARIABLE_ID, // 981
  SPV_OPERAND_TYPE_ID, // 982
  SPV_OPERAND_TYPE_ID, // 983
  SPV_OPERAND_TYPE_ID, // 984
  SPV_OPERAND_TYPE_ID, // 985
  SPV_OPERAND_TYPE_ID, // 986
  SPV_OPERAND_TYPE_ID, // 987
  SPV_OPERAND_TYPE_ID, // 988
  SPV_OPERAND_TYPE_ID, // 989
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 990
  SPV_OPERAND_TYPE_ID, // 991
  SPV_OPERAND_TYPE_ID, // 992
  SPV_OPERAND_TYPE_ID, // 993
  SPV_OPERAND_TYPE_ID, // 994
  SPV_OPERAND_TYPE_VARIABLE_ID, // 995
  SPV_OPERAND_TYPE_ID, // 996
  SPV_OPERAND_TYPE_ID, // 997
  SPV_OPERAND_TYPE_ID, // 998
  SPV_OPERAND_TYPE_ID, // 999
  SPV_OPERAND_TYPE_ID, // 1000
  SPV_OPERAND_TYPE_ID, // 1001
  SPV_OPERAND_TYPE_ID, // 1002
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 1003
  SPV_OPERAND_TYPE_ID, // 1004
  SPV_OPERAND_TYPE_ID, // 1005
  SPV_OPERAND_TYPE_ID, // 1006
  SPV_OPERAND_TYPE_VARIABLE_ID, // 1007
  SPV_OPERAND_TYPE_ID, // 1008
  SPV_OPERAND_TYPE_ID, // 1009
  SPV_OPERAND_TYPE_ID, // 1010
  SPV_OPERAND_TYPE_ID, // 1011
  SPV_OPERAND_TYPE_ID, // 1012
  SPV_OPERAND_TYPE_ID, // 1013
  SPV_OPERAND_TYPE_ID, // 1014
  SPV_OPERAND_TYPE_ID, // 1015
  SPV_OPERAND_TYPE_ID, // 1016
  SPV_OPERAND_TYPE_ID, // 1017
  SPV_OPERAND_TYPE_ID, // 1018
  SPV_OPERAND_TYPE_ID, // 1019
  SPV_OPERAND_TYPE_ID, // 1020
  SPV_OPERAND_TYPE_ID, // 1021
  SPV_OPERAND_TYPE_ID, // 1022
  SPV_OPERAND_TYPE_ID, // 1023
  SPV_OPERAND_TYPE_ID, // 1024
  SPV_OPERAND_TYPE_ID, // 1025
  SPV_OPERAND_TYPE_ID, // 1026
  SPV_OPERAND_TYPE_ID, // 1027
  SPV_OPERAND_TYPE_ID, // 1028
  SPV_OPERAND_TYPE_ID, // 1029
  SPV_OPERAND_TYPE_ID, // 1030
  SPV_OPERAND_TYPE_ID, // 1031
  SPV_OPERAND_TYPE_ID, // 1032
  SPV_OPERAND_TYPE_ID, // 1033
  SPV_OPERAND_TYPE_ID, // 1034
  SPV_OPERAND_TYPE_ID, // 1035
  SPV_OPERAND_TYPE_ID, // 1036
  SPV_OPERAND_TYPE_ID, // 1037
  SPV_OPERAND_TYPE_ID, // 1038
  SPV_OPERAND_TYPE_ID, // 1039
  SPV_OPERAND_TYPE_ID, // 1040
  SPV_OPERAND_TYPE_ID, // 1041
  SPV_OPERAND_TYPE_ID, // 1042
  SPV_OPERAND_TYPE_ID, // 1043
  SPV_OPERAND_TYPE_ID, // 1044
  SPV_OPERAND_TYPE_ID, // 1045
  SPV_OPERAND_TYPE_ID, // 1046
  SPV_OPERAND_TYPE_ID, // 1047
  SPV_OPERAND_TYPE_ID, // 1048
  SPV_OPERAND_TYPE_ID, // 1049
  SPV_OPERAND_TYPE_ID, // 1050
  SPV_OPERAND_TYPE_ID, // 1051
  SPV_OPERAND_TYPE_ID, // 1052
  SPV_OPERAND_TYPE_ID, // 1053
  SPV_OPERAND_TYPE_ID, // 1054
  SPV_OPERAND_TYPE_ID, // 1055
  SPV_OPERAND_TYPE_ID, // 1056
  SPV_OPERAND_TYPE_ID, // 1057
  SPV_OPERAND_TYPE_ID, // 1058
  SPV_OPERAND_TYPE_ID, // 1059
  SPV_OPERAND_TYPE_ID, // 1060
  SPV_OPERAND_TYPE_ID, // 1061
  SPV_OPERAND_TYPE_ID, // 1062
  SPV_OPERAND_TYPE_ID, // 1063
  SPV_OPERAND_TYPE_ID, // 1064
  SPV_OPERAND_TYPE_ID, // 1065
  SPV_OPERAND_TYPE_ID, // 1066
  SPV_OPERAND_TYPE_ID, // 1067
  SPV_OPERAND_TYPE_ID, // 1068
  SPV_OPERAND_TYPE_ID, // 1069
  SPV_OPERAND_TYPE_ID, // 1070
  SPV_OPERAND_TYPE_ID, // 1071
  SPV_OPERAND_TYPE_ID, // 1072
  SPV_OPERAND_TYPE_ID, // 1073
  SPV_OPERAND_TYPE_ID, // 1074
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1075
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1076
  SPV_OPERAND_TYPE_ID, // 1077
  SPV_OPERAND_TYPE_SOURCE_LANGUAGE, // 1078
  SPV_OPERAND_TYPE_ID, // 1079
  SPV_OPERAND_TYPE_ID, // 1080
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING, // 1081
  SPV_OPERAND_TYPE_ID, // 1082
  SPV_OPERAND_TYPE_STORAGE_CLASS, // 1083
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1084
  SPV_OPERAND_TYPE_ID, // 1085
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER, // 1086
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1087
  SPV_OPERAND_TYPE_ID, // 1088
  SPV_OPERAND_TYPE_VARIABLE_ID, // 1089
  SPV_OPERAND_TYPE_ID, // 1090
  SPV_OPERAND_TYPE_ID, // 1091
  SPV_OPERAND_TYPE_ID, // 1092
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1093
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1094
  SPV_OPERAND_TYPE_ID, // 1095
  SPV_OPERAND_TYPE_ID, // 1096
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1097
  SPV_OPERAND_TYPE_VARIABLE_ID, // 1098
  SPV_OPERAND_TYPE_ID, // 1099
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE, // 1100
  SPV_OPERAND_TYPE_ID, // 1101
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1102
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1103
  SPV_OPERAND_TYPE_ID, // 1104
  SPV_OPERAND_TYPE_ID, // 1105
  SPV_OPERAND_TYPE_ID, // 1106
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1107
  SPV_OPERAND_TYPE_VARIABLE_ID, // 1108
  SPV_OPERAND_TYPE_ID, // 1109
  SPV_OPERAND_TYPE_ID, // 1110
  SPV_OPERAND_TYPE_ID, // 1111
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1112
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1113
  SPV_OPERAND_TYPE_ID, // 1114
  SPV_OPERAND_TYPE_ID, // 1115
  SPV_OPERAND_TYPE_ID, // 1116
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1117
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 1118
  SPV_OPERAND_TYPE_ID, // 1119
  SPV_OPERAND_TYPE_ID, // 1120
  SPV_OPERAND_TYPE_ID, // 1121
  SPV_OPERAND_TYPE_ID, // 1122
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1123
  SPV_OPERAND_TYPE_ID, // 1124
  SPV_OPERAND_TYPE_ID, // 1125
  SPV_OPERAND_TYPE_ID, // 1126
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1127
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1128
  SPV_OPERAND_TYPE_ID, // 1129
  SPV_OPERAND_TYPE_ID, // 1130
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1131
  SPV_OPERAND_TYPE_ID, // 1132
  SPV_OPERAND_TYPE_ID, // 1133
  SPV_OPERAND_TYPE_ID, // 1134
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1135
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1136
  SPV_OPERAND_TYPE_ID, // 1137
  SPV_OPERAND_TYPE_ID, // 1138
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1139
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1140
  SPV_OPERAND_TYPE_ID, // 1141
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 1142
  SPV_OPERAND_TYPE_ID, // 1143
  SPV_OPERAND_TYPE_ID, // 1144
  SPV_OPERAND_TYPE_ID, // 1145
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1146
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1147
  SPV_OPERAND_TYPE_ID, // 1148
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1149
  SPV_OPERAND_TYPE_OPTIONAL_LITERAL_INTEGER, // 1150
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION, // 1151
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 1152
  SPV_OPERAND_TYPE_ID, // 1153
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY, // 1154
  SPV_OPERAND_TYPE_ID, // 1155
  SPV_OPERAND_TYPE_ID, // 1156
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1157
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1158
  SPV_OPERAND_TYPE_ID, // 1159
  SPV_OPERAND_TYPE_ID, // 1160
  SPV_OPERAND_TYPE_ID, // 1161
  SPV_OPERAND_TYPE_ID, // 1162
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1163
  SPV_OPERAND_TYPE_ID, // 1164
  SPV_OPERAND_TYPE_ID, // 1165
  SPV_OPERAND_TYPE_ID, // 1166
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1167
  SPV_OPERAND_TYPE_ID, // 1168
  SPV_OPERAND_TYPE_ID, // 1169
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1170
  SPV_OPERAND_TYPE_ID, // 1171
  SPV_OPERAND_TYPE_ID, // 1172
  SPV_OPERAND_TYPE_ID, // 1173
  SPV_OPERAND_TYPE_FP_ROUNDING_MODE, // 1174
};
