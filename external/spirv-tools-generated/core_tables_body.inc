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
    case Extension::kSPV_EXT_demote_to_helper_invocation: return IR(1265, 36);
    case Extension::kSPV_EXT_descriptor_heap: return IR(1301, 24);
    case Extension::kSPV_EXT_descriptor_indexing: return IR(1325, 28);
    case Extension::kSPV_EXT_float8: return IR(1353, 15);
    case Extension::kSPV_EXT_fragment_fully_covered: return IR(1368, 31);
    case Extension::kSPV_EXT_fragment_invocation_density: return IR(1399, 36);
    case Extension::kSPV_EXT_fragment_shader_interlock: return IR(1435, 34);
    case Extension::kSPV_EXT_long_vector: return IR(1469, 20);
    case Extension::kSPV_EXT_mesh_shader: return IR(1489, 20);
    case Extension::kSPV_EXT_ocp_microscaling_types: return IR(1509, 31);
    case Extension::kSPV_EXT_opacity_micromap: return IR(1540, 25);
    case Extension::kSPV_EXT_optnone: return IR(1565, 16);
    case Extension::kSPV_EXT_physical_storage_buffer: return IR(1581, 32);
    case Extension::kSPV_EXT_relaxed_printf_string_address_space: return IR(1613, 44);
    case Extension::kSPV_EXT_replicated_composites: return IR(1657, 30);
    case Extension::kSPV_EXT_shader_64bit_indexing: return IR(1687, 30);
    case Extension::kSPV_EXT_shader_atomic_float16_add: return IR(1717, 34);
    case Extension::kSPV_EXT_shader_atomic_float_add: return IR(1751, 32);
    case Extension::kSPV_EXT_shader_atomic_float_min_max: return IR(1783, 36);
    case Extension::kSPV_EXT_shader_image_int64: return IR(1819, 27);
    case Extension::kSPV_EXT_shader_invocation_reorder: return IR(1846, 34);
    case Extension::kSPV_EXT_shader_stencil_export: return IR(1880, 30);
    case Extension::kSPV_EXT_shader_subgroup_partitioned: return IR(1910, 36);
    case Extension::kSPV_EXT_shader_tile_image: return IR(1946, 26);
    case Extension::kSPV_EXT_shader_viewport_index_layer: return IR(1972, 36);
    case Extension::kSPV_EXT_split_barrier: return IR(2008, 22);
    case Extension::kSPV_GOOGLE_decorate_string: return IR(2030, 27);
    case Extension::kSPV_GOOGLE_hlsl_functionality1: return IR(2057, 31);
    case Extension::kSPV_GOOGLE_user_type: return IR(2088, 21);
    case Extension::kSPV_INTEL_16bit_atomics: return IR(2109, 24);
    case Extension::kSPV_INTEL_2d_block_io: return IR(2133, 22);
    case Extension::kSPV_INTEL_arbitrary_precision_fixed_point: return IR(2155, 42);
    case Extension::kSPV_INTEL_arbitrary_precision_floating_point: return IR(2197, 45);
    case Extension::kSPV_INTEL_arbitrary_precision_integers: return IR(2242, 39);
    case Extension::kSPV_INTEL_bfloat16_conversion: return IR(2281, 30);
    case Extension::kSPV_INTEL_bindless_images: return IR(2311, 26);
    case Extension::kSPV_INTEL_blocking_pipes: return IR(2337, 25);
    case Extension::kSPV_INTEL_cache_controls: return IR(2362, 25);
    case Extension::kSPV_INTEL_debug_module: return IR(2387, 23);
    case Extension::kSPV_INTEL_device_barrier: return IR(2410, 25);
    case Extension::kSPV_INTEL_device_side_avc_motion_estimation: return IR(2435, 44);
    case Extension::kSPV_INTEL_float_controls2: return IR(2479, 26);
    case Extension::kSPV_INTEL_fp_conversions: return IR(2505, 25);
    case Extension::kSPV_INTEL_fp_fast_math_mode: return IR(2530, 28);
    case Extension::kSPV_INTEL_fp_max_error: return IR(2558, 23);
    case Extension::kSPV_INTEL_fpga_argument_interfaces: return IR(2581, 35);
    case Extension::kSPV_INTEL_fpga_buffer_location: return IR(2616, 31);
    case Extension::kSPV_INTEL_fpga_cluster_attributes: return IR(2647, 34);
    case Extension::kSPV_INTEL_fpga_dsp_control: return IR(2681, 27);
    case Extension::kSPV_INTEL_fpga_invocation_pipelining_attributes: return IR(2708, 48);
    case Extension::kSPV_INTEL_fpga_latency_control: return IR(2756, 31);
    case Extension::kSPV_INTEL_fpga_loop_controls: return IR(2787, 29);
    case Extension::kSPV_INTEL_fpga_memory_accesses: return IR(2816, 31);
    case Extension::kSPV_INTEL_fpga_memory_attributes: return IR(2847, 33);
    case Extension::kSPV_INTEL_fpga_reg: return IR(2880, 19);
    case Extension::kSPV_INTEL_function_pointers: return IR(2899, 28);
    case Extension::kSPV_INTEL_function_variants: return IR(2927, 28);
    case Extension::kSPV_INTEL_global_variable_fpga_decorations: return IR(2955, 43);
    case Extension::kSPV_INTEL_global_variable_host_access: return IR(2998, 38);
    case Extension::kSPV_INTEL_inline_assembly: return IR(3036, 26);
    case Extension::kSPV_INTEL_int4: return IR(3062, 15);
    case Extension::kSPV_INTEL_io_pipes: return IR(3077, 19);
    case Extension::kSPV_INTEL_kernel_attributes: return IR(3096, 28);
    case Extension::kSPV_INTEL_long_composites: return IR(3124, 26);
    case Extension::kSPV_INTEL_loop_fuse: return IR(3150, 20);
    case Extension::kSPV_INTEL_masked_gather_scatter: return IR(3170, 32);
    case Extension::kSPV_INTEL_maximum_registers: return IR(3202, 28);
    case Extension::kSPV_INTEL_media_block_io: return IR(3230, 25);
    case Extension::kSPV_INTEL_memory_access_aliasing: return IR(3255, 33);
    case Extension::kSPV_INTEL_optnone: return IR(3288, 18);
    case Extension::kSPV_INTEL_pause: return IR(3306, 16);
    case Extension::kSPV_INTEL_predicated_io: return IR(3322, 24);
    case Extension::kSPV_INTEL_rounded_divide_sqrt: return IR(3346, 30);
    case Extension::kSPV_INTEL_runtime_aligned: return IR(3376, 26);
    case Extension::kSPV_INTEL_shader_integer_functions2: return IR(3402, 36);
    case Extension::kSPV_INTEL_split_barrier: return IR(3438, 24);
    case Extension::kSPV_INTEL_subgroup_bitcast_shuffle: return IR(3462, 35);
    case Extension::kSPV_INTEL_subgroup_buffer_prefetch: return IR(3497, 35);
    case Extension::kSPV_INTEL_subgroup_matrix_multiply_accumulate: return IR(3532, 46);
    case Extension::kSPV_INTEL_subgroups: return IR(3578, 20);
    case Extension::kSPV_INTEL_task_sequence: return IR(3598, 24);
    case Extension::kSPV_INTEL_tensor_float32_conversion: return IR(3622, 36);
    case Extension::kSPV_INTEL_ternary_bitwise_function: return IR(3658, 35);
    case Extension::kSPV_INTEL_unstructured_loop_controls: return IR(3693, 37);
    case Extension::kSPV_INTEL_usm_storage_classes: return IR(3730, 30);
    case Extension::kSPV_INTEL_variable_length_array: return IR(3760, 32);
    case Extension::kSPV_INTEL_vector_compute: return IR(3792, 25);
    case Extension::kSPV_KHR_16bit_storage: return IR(3817, 22);
    case Extension::kSPV_KHR_8bit_storage: return IR(3839, 21);
    case Extension::kSPV_KHR_abort: return IR(3860, 14);
    case Extension::kSPV_KHR_bfloat16: return IR(3874, 17);
    case Extension::kSPV_KHR_bit_instructions: return IR(3891, 25);
    case Extension::kSPV_KHR_compute_shader_derivatives: return IR(3916, 35);
    case Extension::kSPV_KHR_constant_data: return IR(3951, 22);
    case Extension::kSPV_KHR_cooperative_matrix: return IR(3973, 27);
    case Extension::kSPV_KHR_device_group: return IR(4000, 21);
    case Extension::kSPV_KHR_expect_assume: return IR(4021, 22);
    case Extension::kSPV_KHR_float_controls: return IR(4043, 23);
    case Extension::kSPV_KHR_float_controls2: return IR(4066, 24);
    case Extension::kSPV_KHR_fma: return IR(4090, 12);
    case Extension::kSPV_KHR_fragment_shader_barycentric: return IR(4102, 36);
    case Extension::kSPV_KHR_fragment_shading_rate: return IR(4138, 30);
    case Extension::kSPV_KHR_integer_dot_product: return IR(4168, 28);
    case Extension::kSPV_KHR_linkonce_odr: return IR(4196, 21);
    case Extension::kSPV_KHR_maximal_reconvergence: return IR(4217, 30);
    case Extension::kSPV_KHR_multiview: return IR(4247, 18);
    case Extension::kSPV_KHR_no_integer_wrap_decoration: return IR(4265, 35);
    case Extension::kSPV_KHR_non_semantic_info: return IR(4300, 26);
    case Extension::kSPV_KHR_opacity_micromap: return IR(4326, 25);
    case Extension::kSPV_KHR_physical_storage_buffer: return IR(4351, 32);
    case Extension::kSPV_KHR_poison_freeze: return IR(4383, 22);
    case Extension::kSPV_KHR_post_depth_coverage: return IR(4405, 28);
    case Extension::kSPV_KHR_quad_control: return IR(4433, 21);
    case Extension::kSPV_KHR_ray_cull_mask: return IR(4454, 22);
    case Extension::kSPV_KHR_ray_query: return IR(4476, 18);
    case Extension::kSPV_KHR_ray_tracing: return IR(4494, 20);
    case Extension::kSPV_KHR_ray_tracing_position_fetch: return IR(4514, 35);
    case Extension::kSPV_KHR_relaxed_extended_instruction: return IR(4549, 37);
    case Extension::kSPV_KHR_shader_atomic_counter_ops: return IR(4586, 34);
    case Extension::kSPV_KHR_shader_ballot: return IR(4620, 22);
    case Extension::kSPV_KHR_shader_clock: return IR(4642, 21);
    case Extension::kSPV_KHR_shader_draw_parameters: return IR(4663, 31);
    case Extension::kSPV_KHR_storage_buffer_storage_class: return IR(4694, 37);
    case Extension::kSPV_KHR_subgroup_rotate: return IR(4731, 24);
    case Extension::kSPV_KHR_subgroup_uniform_control_flow: return IR(4755, 38);
    case Extension::kSPV_KHR_subgroup_vote: return IR(4793, 22);
    case Extension::kSPV_KHR_terminate_invocation: return IR(4815, 29);
    case Extension::kSPV_KHR_uniform_group_instructions: return IR(4844, 35);
    case Extension::kSPV_KHR_untyped_pointers: return IR(4879, 25);
    case Extension::kSPV_KHR_variable_pointers: return IR(4904, 26);
    case Extension::kSPV_KHR_vulkan_memory_model: return IR(4930, 28);
    case Extension::kSPV_KHR_workgroup_memory_explicit_layout: return IR(4958, 41);
    case Extension::kSPV_NVX_multiview_per_view_attributes: return IR(4999, 38);
    case Extension::kSPV_NV_bindless_texture: return IR(5037, 24);
    case Extension::kSPV_NV_cluster_acceleration_structure: return IR(5061, 38);
    case Extension::kSPV_NV_compute_shader_derivatives: return IR(5099, 34);
    case Extension::kSPV_NV_cooperative_matrix: return IR(5133, 26);
    case Extension::kSPV_NV_cooperative_matrix2: return IR(5159, 27);
    case Extension::kSPV_NV_cooperative_matrix_decode_vector: return IR(5186, 40);
    case Extension::kSPV_NV_cooperative_vector: return IR(5226, 26);
    case Extension::kSPV_NV_displacement_micromap: return IR(5252, 29);
    case Extension::kSPV_NV_fragment_shader_barycentric: return IR(5281, 35);
    case Extension::kSPV_NV_geometry_shader_passthrough: return IR(5316, 35);
    case Extension::kSPV_NV_linear_swept_spheres: return IR(5351, 28);
    case Extension::kSPV_NV_mesh_shader: return IR(5379, 19);
    case Extension::kSPV_NV_push_constant_bank: return IR(5398, 26);
    case Extension::kSPV_NV_raw_access_chains: return IR(5424, 25);
    case Extension::kSPV_NV_ray_tracing: return IR(5449, 19);
    case Extension::kSPV_NV_ray_tracing_motion_blur: return IR(5468, 31);
    case Extension::kSPV_NV_sample_mask_override_coverage: return IR(5499, 37);
    case Extension::kSPV_NV_shader_atomic_fp16_vector: return IR(5536, 33);
    case Extension::kSPV_NV_shader_image_footprint: return IR(5569, 30);
    case Extension::kSPV_NV_shader_invocation_reorder: return IR(5599, 33);
    case Extension::kSPV_NV_shader_sm_builtins: return IR(5632, 26);
    case Extension::kSPV_NV_shader_subgroup_partitioned: return IR(5658, 35);
    case Extension::kSPV_NV_shading_rate: return IR(5693, 20);
    case Extension::kSPV_NV_stereo_view_rendering: return IR(5713, 29);
    case Extension::kSPV_NV_tensor_addressing: return IR(5742, 25);
    case Extension::kSPV_NV_viewport_array2: return IR(5767, 23);
    case Extension::kSPV_QCOM_bfloat16_muladd: return IR(5790, 25);
    case Extension::kSPV_QCOM_cooperative_matrix_conversion: return IR(5815, 39);
    case Extension::kSPV_QCOM_image_processing: return IR(5854, 26);
    case Extension::kSPV_QCOM_image_processing2: return IR(5880, 27);
    case Extension::kSPV_QCOM_image_processing3: return IR(5907, 27);
    case Extension::kSPV_QCOM_multiple_wait_queues: return IR(5934, 30);
    case Extension::kSPV_QCOM_subgroup_size: return IR(5964, 23);
    case Extension::kSPV_QCOM_tile_shading: return IR(5987, 22);
    case Extension::kSPV_SAMSUNG_intrinsic: return IR(6009, 22);
    case Extension::kSPV_VALIDATOR_ignore_type_decl_unique: return IR(6031, 38);
    case Extension::kSPV_VALVE_mixed_float_dot_product: return IR(6069, 34);
    default: break;
  }
  return {};
}

// Extension names and values, ordered by name
// The fields in order are:
//   name, indexing into kStrings
//   enum value
static const std::array<NameValue,211> kExtensionNames{{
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
    {IR(1265, 36), static_cast<uint32_t>(kSPV_EXT_demote_to_helper_invocation)},
    {IR(1301, 24), static_cast<uint32_t>(kSPV_EXT_descriptor_heap)},
    {IR(1325, 28), static_cast<uint32_t>(kSPV_EXT_descriptor_indexing)},
    {IR(1353, 15), static_cast<uint32_t>(kSPV_EXT_float8)},
    {IR(1368, 31), static_cast<uint32_t>(kSPV_EXT_fragment_fully_covered)},
    {IR(1399, 36), static_cast<uint32_t>(kSPV_EXT_fragment_invocation_density)},
    {IR(1435, 34), static_cast<uint32_t>(kSPV_EXT_fragment_shader_interlock)},
    {IR(1469, 20), static_cast<uint32_t>(kSPV_EXT_long_vector)},
    {IR(1489, 20), static_cast<uint32_t>(kSPV_EXT_mesh_shader)},
    {IR(1509, 31), static_cast<uint32_t>(kSPV_EXT_ocp_microscaling_types)},
    {IR(1540, 25), static_cast<uint32_t>(kSPV_EXT_opacity_micromap)},
    {IR(1565, 16), static_cast<uint32_t>(kSPV_EXT_optnone)},
    {IR(1581, 32), static_cast<uint32_t>(kSPV_EXT_physical_storage_buffer)},
    {IR(1613, 44), static_cast<uint32_t>(kSPV_EXT_relaxed_printf_string_address_space)},
    {IR(1657, 30), static_cast<uint32_t>(kSPV_EXT_replicated_composites)},
    {IR(1687, 30), static_cast<uint32_t>(kSPV_EXT_shader_64bit_indexing)},
    {IR(1717, 34), static_cast<uint32_t>(kSPV_EXT_shader_atomic_float16_add)},
    {IR(1751, 32), static_cast<uint32_t>(kSPV_EXT_shader_atomic_float_add)},
    {IR(1783, 36), static_cast<uint32_t>(kSPV_EXT_shader_atomic_float_min_max)},
    {IR(1819, 27), static_cast<uint32_t>(kSPV_EXT_shader_image_int64)},
    {IR(1846, 34), static_cast<uint32_t>(kSPV_EXT_shader_invocation_reorder)},
    {IR(1880, 30), static_cast<uint32_t>(kSPV_EXT_shader_stencil_export)},
    {IR(1910, 36), static_cast<uint32_t>(kSPV_EXT_shader_subgroup_partitioned)},
    {IR(1946, 26), static_cast<uint32_t>(kSPV_EXT_shader_tile_image)},
    {IR(1972, 36), static_cast<uint32_t>(kSPV_EXT_shader_viewport_index_layer)},
    {IR(2008, 22), static_cast<uint32_t>(kSPV_EXT_split_barrier)},
    {IR(2030, 27), static_cast<uint32_t>(kSPV_GOOGLE_decorate_string)},
    {IR(2057, 31), static_cast<uint32_t>(kSPV_GOOGLE_hlsl_functionality1)},
    {IR(2088, 21), static_cast<uint32_t>(kSPV_GOOGLE_user_type)},
    {IR(2109, 24), static_cast<uint32_t>(kSPV_INTEL_16bit_atomics)},
    {IR(2133, 22), static_cast<uint32_t>(kSPV_INTEL_2d_block_io)},
    {IR(2155, 42), static_cast<uint32_t>(kSPV_INTEL_arbitrary_precision_fixed_point)},
    {IR(2197, 45), static_cast<uint32_t>(kSPV_INTEL_arbitrary_precision_floating_point)},
    {IR(2242, 39), static_cast<uint32_t>(kSPV_INTEL_arbitrary_precision_integers)},
    {IR(2281, 30), static_cast<uint32_t>(kSPV_INTEL_bfloat16_conversion)},
    {IR(2311, 26), static_cast<uint32_t>(kSPV_INTEL_bindless_images)},
    {IR(2337, 25), static_cast<uint32_t>(kSPV_INTEL_blocking_pipes)},
    {IR(2362, 25), static_cast<uint32_t>(kSPV_INTEL_cache_controls)},
    {IR(2387, 23), static_cast<uint32_t>(kSPV_INTEL_debug_module)},
    {IR(2410, 25), static_cast<uint32_t>(kSPV_INTEL_device_barrier)},
    {IR(2435, 44), static_cast<uint32_t>(kSPV_INTEL_device_side_avc_motion_estimation)},
    {IR(2479, 26), static_cast<uint32_t>(kSPV_INTEL_float_controls2)},
    {IR(2505, 25), static_cast<uint32_t>(kSPV_INTEL_fp_conversions)},
    {IR(2530, 28), static_cast<uint32_t>(kSPV_INTEL_fp_fast_math_mode)},
    {IR(2558, 23), static_cast<uint32_t>(kSPV_INTEL_fp_max_error)},
    {IR(2581, 35), static_cast<uint32_t>(kSPV_INTEL_fpga_argument_interfaces)},
    {IR(2616, 31), static_cast<uint32_t>(kSPV_INTEL_fpga_buffer_location)},
    {IR(2647, 34), static_cast<uint32_t>(kSPV_INTEL_fpga_cluster_attributes)},
    {IR(2681, 27), static_cast<uint32_t>(kSPV_INTEL_fpga_dsp_control)},
    {IR(2708, 48), static_cast<uint32_t>(kSPV_INTEL_fpga_invocation_pipelining_attributes)},
    {IR(2756, 31), static_cast<uint32_t>(kSPV_INTEL_fpga_latency_control)},
    {IR(2787, 29), static_cast<uint32_t>(kSPV_INTEL_fpga_loop_controls)},
    {IR(2816, 31), static_cast<uint32_t>(kSPV_INTEL_fpga_memory_accesses)},
    {IR(2847, 33), static_cast<uint32_t>(kSPV_INTEL_fpga_memory_attributes)},
    {IR(2880, 19), static_cast<uint32_t>(kSPV_INTEL_fpga_reg)},
    {IR(2899, 28), static_cast<uint32_t>(kSPV_INTEL_function_pointers)},
    {IR(2927, 28), static_cast<uint32_t>(kSPV_INTEL_function_variants)},
    {IR(2955, 43), static_cast<uint32_t>(kSPV_INTEL_global_variable_fpga_decorations)},
    {IR(2998, 38), static_cast<uint32_t>(kSPV_INTEL_global_variable_host_access)},
    {IR(3036, 26), static_cast<uint32_t>(kSPV_INTEL_inline_assembly)},
    {IR(3062, 15), static_cast<uint32_t>(kSPV_INTEL_int4)},
    {IR(3077, 19), static_cast<uint32_t>(kSPV_INTEL_io_pipes)},
    {IR(3096, 28), static_cast<uint32_t>(kSPV_INTEL_kernel_attributes)},
    {IR(3124, 26), static_cast<uint32_t>(kSPV_INTEL_long_composites)},
    {IR(3150, 20), static_cast<uint32_t>(kSPV_INTEL_loop_fuse)},
    {IR(3170, 32), static_cast<uint32_t>(kSPV_INTEL_masked_gather_scatter)},
    {IR(3202, 28), static_cast<uint32_t>(kSPV_INTEL_maximum_registers)},
    {IR(3230, 25), static_cast<uint32_t>(kSPV_INTEL_media_block_io)},
    {IR(3255, 33), static_cast<uint32_t>(kSPV_INTEL_memory_access_aliasing)},
    {IR(3288, 18), static_cast<uint32_t>(kSPV_INTEL_optnone)},
    {IR(3306, 16), static_cast<uint32_t>(kSPV_INTEL_pause)},
    {IR(3322, 24), static_cast<uint32_t>(kSPV_INTEL_predicated_io)},
    {IR(3346, 30), static_cast<uint32_t>(kSPV_INTEL_rounded_divide_sqrt)},
    {IR(3376, 26), static_cast<uint32_t>(kSPV_INTEL_runtime_aligned)},
    {IR(3402, 36), static_cast<uint32_t>(kSPV_INTEL_shader_integer_functions2)},
    {IR(3438, 24), static_cast<uint32_t>(kSPV_INTEL_split_barrier)},
    {IR(3462, 35), static_cast<uint32_t>(kSPV_INTEL_subgroup_bitcast_shuffle)},
    {IR(3497, 35), static_cast<uint32_t>(kSPV_INTEL_subgroup_buffer_prefetch)},
    {IR(3532, 46), static_cast<uint32_t>(kSPV_INTEL_subgroup_matrix_multiply_accumulate)},
    {IR(3578, 20), static_cast<uint32_t>(kSPV_INTEL_subgroups)},
    {IR(3598, 24), static_cast<uint32_t>(kSPV_INTEL_task_sequence)},
    {IR(3622, 36), static_cast<uint32_t>(kSPV_INTEL_tensor_float32_conversion)},
    {IR(3658, 35), static_cast<uint32_t>(kSPV_INTEL_ternary_bitwise_function)},
    {IR(3693, 37), static_cast<uint32_t>(kSPV_INTEL_unstructured_loop_controls)},
    {IR(3730, 30), static_cast<uint32_t>(kSPV_INTEL_usm_storage_classes)},
    {IR(3760, 32), static_cast<uint32_t>(kSPV_INTEL_variable_length_array)},
    {IR(3792, 25), static_cast<uint32_t>(kSPV_INTEL_vector_compute)},
    {IR(3817, 22), static_cast<uint32_t>(kSPV_KHR_16bit_storage)},
    {IR(3839, 21), static_cast<uint32_t>(kSPV_KHR_8bit_storage)},
    {IR(3860, 14), static_cast<uint32_t>(kSPV_KHR_abort)},
    {IR(3874, 17), static_cast<uint32_t>(kSPV_KHR_bfloat16)},
    {IR(3891, 25), static_cast<uint32_t>(kSPV_KHR_bit_instructions)},
    {IR(3916, 35), static_cast<uint32_t>(kSPV_KHR_compute_shader_derivatives)},
    {IR(3951, 22), static_cast<uint32_t>(kSPV_KHR_constant_data)},
    {IR(3973, 27), static_cast<uint32_t>(kSPV_KHR_cooperative_matrix)},
    {IR(4000, 21), static_cast<uint32_t>(kSPV_KHR_device_group)},
    {IR(4021, 22), static_cast<uint32_t>(kSPV_KHR_expect_assume)},
    {IR(4043, 23), static_cast<uint32_t>(kSPV_KHR_float_controls)},
    {IR(4066, 24), static_cast<uint32_t>(kSPV_KHR_float_controls2)},
    {IR(4090, 12), static_cast<uint32_t>(kSPV_KHR_fma)},
    {IR(4102, 36), static_cast<uint32_t>(kSPV_KHR_fragment_shader_barycentric)},
    {IR(4138, 30), static_cast<uint32_t>(kSPV_KHR_fragment_shading_rate)},
    {IR(4168, 28), static_cast<uint32_t>(kSPV_KHR_integer_dot_product)},
    {IR(4196, 21), static_cast<uint32_t>(kSPV_KHR_linkonce_odr)},
    {IR(4217, 30), static_cast<uint32_t>(kSPV_KHR_maximal_reconvergence)},
    {IR(4247, 18), static_cast<uint32_t>(kSPV_KHR_multiview)},
    {IR(4265, 35), static_cast<uint32_t>(kSPV_KHR_no_integer_wrap_decoration)},
    {IR(4300, 26), static_cast<uint32_t>(kSPV_KHR_non_semantic_info)},
    {IR(4326, 25), static_cast<uint32_t>(kSPV_KHR_opacity_micromap)},
    {IR(4351, 32), static_cast<uint32_t>(kSPV_KHR_physical_storage_buffer)},
    {IR(4383, 22), static_cast<uint32_t>(kSPV_KHR_poison_freeze)},
    {IR(4405, 28), static_cast<uint32_t>(kSPV_KHR_post_depth_coverage)},
    {IR(4433, 21), static_cast<uint32_t>(kSPV_KHR_quad_control)},
    {IR(4454, 22), static_cast<uint32_t>(kSPV_KHR_ray_cull_mask)},
    {IR(4476, 18), static_cast<uint32_t>(kSPV_KHR_ray_query)},
    {IR(4494, 20), static_cast<uint32_t>(kSPV_KHR_ray_tracing)},
    {IR(4514, 35), static_cast<uint32_t>(kSPV_KHR_ray_tracing_position_fetch)},
    {IR(4549, 37), static_cast<uint32_t>(kSPV_KHR_relaxed_extended_instruction)},
    {IR(4586, 34), static_cast<uint32_t>(kSPV_KHR_shader_atomic_counter_ops)},
    {IR(4620, 22), static_cast<uint32_t>(kSPV_KHR_shader_ballot)},
    {IR(4642, 21), static_cast<uint32_t>(kSPV_KHR_shader_clock)},
    {IR(4663, 31), static_cast<uint32_t>(kSPV_KHR_shader_draw_parameters)},
    {IR(4694, 37), static_cast<uint32_t>(kSPV_KHR_storage_buffer_storage_class)},
    {IR(4731, 24), static_cast<uint32_t>(kSPV_KHR_subgroup_rotate)},
    {IR(4755, 38), static_cast<uint32_t>(kSPV_KHR_subgroup_uniform_control_flow)},
    {IR(4793, 22), static_cast<uint32_t>(kSPV_KHR_subgroup_vote)},
    {IR(4815, 29), static_cast<uint32_t>(kSPV_KHR_terminate_invocation)},
    {IR(4844, 35), static_cast<uint32_t>(kSPV_KHR_uniform_group_instructions)},
    {IR(4879, 25), static_cast<uint32_t>(kSPV_KHR_untyped_pointers)},
    {IR(4904, 26), static_cast<uint32_t>(kSPV_KHR_variable_pointers)},
    {IR(4930, 28), static_cast<uint32_t>(kSPV_KHR_vulkan_memory_model)},
    {IR(4958, 41), static_cast<uint32_t>(kSPV_KHR_workgroup_memory_explicit_layout)},
    {IR(4999, 38), static_cast<uint32_t>(kSPV_NVX_multiview_per_view_attributes)},
    {IR(5037, 24), static_cast<uint32_t>(kSPV_NV_bindless_texture)},
    {IR(5061, 38), static_cast<uint32_t>(kSPV_NV_cluster_acceleration_structure)},
    {IR(5099, 34), static_cast<uint32_t>(kSPV_NV_compute_shader_derivatives)},
    {IR(5133, 26), static_cast<uint32_t>(kSPV_NV_cooperative_matrix)},
    {IR(5159, 27), static_cast<uint32_t>(kSPV_NV_cooperative_matrix2)},
    {IR(5186, 40), static_cast<uint32_t>(kSPV_NV_cooperative_matrix_decode_vector)},
    {IR(5226, 26), static_cast<uint32_t>(kSPV_NV_cooperative_vector)},
    {IR(5252, 29), static_cast<uint32_t>(kSPV_NV_displacement_micromap)},
    {IR(5281, 35), static_cast<uint32_t>(kSPV_NV_fragment_shader_barycentric)},
    {IR(5316, 35), static_cast<uint32_t>(kSPV_NV_geometry_shader_passthrough)},
    {IR(5351, 28), static_cast<uint32_t>(kSPV_NV_linear_swept_spheres)},
    {IR(5379, 19), static_cast<uint32_t>(kSPV_NV_mesh_shader)},
    {IR(5398, 26), static_cast<uint32_t>(kSPV_NV_push_constant_bank)},
    {IR(5424, 25), static_cast<uint32_t>(kSPV_NV_raw_access_chains)},
    {IR(5449, 19), static_cast<uint32_t>(kSPV_NV_ray_tracing)},
    {IR(5468, 31), static_cast<uint32_t>(kSPV_NV_ray_tracing_motion_blur)},
    {IR(5499, 37), static_cast<uint32_t>(kSPV_NV_sample_mask_override_coverage)},
    {IR(5536, 33), static_cast<uint32_t>(kSPV_NV_shader_atomic_fp16_vector)},
    {IR(5569, 30), static_cast<uint32_t>(kSPV_NV_shader_image_footprint)},
    {IR(5599, 33), static_cast<uint32_t>(kSPV_NV_shader_invocation_reorder)},
    {IR(5632, 26), static_cast<uint32_t>(kSPV_NV_shader_sm_builtins)},
    {IR(5658, 35), static_cast<uint32_t>(kSPV_NV_shader_subgroup_partitioned)},
    {IR(5693, 20), static_cast<uint32_t>(kSPV_NV_shading_rate)},
    {IR(5713, 29), static_cast<uint32_t>(kSPV_NV_stereo_view_rendering)},
    {IR(5742, 25), static_cast<uint32_t>(kSPV_NV_tensor_addressing)},
    {IR(5767, 23), static_cast<uint32_t>(kSPV_NV_viewport_array2)},
    {IR(5790, 25), static_cast<uint32_t>(kSPV_QCOM_bfloat16_muladd)},
    {IR(5815, 39), static_cast<uint32_t>(kSPV_QCOM_cooperative_matrix_conversion)},
    {IR(5854, 26), static_cast<uint32_t>(kSPV_QCOM_image_processing)},
    {IR(5880, 27), static_cast<uint32_t>(kSPV_QCOM_image_processing2)},
    {IR(5907, 27), static_cast<uint32_t>(kSPV_QCOM_image_processing3)},
    {IR(5934, 30), static_cast<uint32_t>(kSPV_QCOM_multiple_wait_queues)},
    {IR(5964, 23), static_cast<uint32_t>(kSPV_QCOM_subgroup_size)},
    {IR(5987, 22), static_cast<uint32_t>(kSPV_QCOM_tile_shading)},
    {IR(6009, 22), static_cast<uint32_t>(kSPV_SAMSUNG_intrinsic)},
    {IR(6031, 38), static_cast<uint32_t>(kSPV_VALIDATOR_ignore_type_decl_unique)},
    {IR(6069, 34), static_cast<uint32_t>(kSPV_VALVE_mixed_float_dot_product)},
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
static const std::array<OperandDesc, 1264> kOperandsByValue{{
  {0,IR(0, 0),IR(6103, 9)/* ReadOnly */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {1,IR(0, 0),IR(6119, 10)/* WriteOnly */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {2,IR(0, 0),IR(6129, 10)/* ReadWrite */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {0,IR(0, 0),IR(6139, 8)/* Logical */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {1,IR(0, 0),IR(6147, 11)/* Physical32 */,IR(0, 0),IR(1, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {2,IR(0, 0),IR(6168, 11)/* Physical64 */,IR(0, 0),IR(1, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {5348,IR(0, 0),IR(6179, 24)/* PhysicalStorageBuffer64 */,IR(0, 1),IR(2, 1),IR(0, 2),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {0,IR(0, 0),IR(6261, 9)/* Position */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {1,IR(0, 0),IR(6277, 10)/* PointSize */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {3,IR(0, 0),IR(6287, 13)/* ClipDistance */,IR(0, 0),IR(4, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4,IR(0, 0),IR(6300, 13)/* CullDistance */,IR(0, 0),IR(5, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5,IR(0, 0),IR(6313, 9)/* VertexId */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {6,IR(0, 0),IR(6322, 11)/* InstanceId */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {7,IR(0, 0),IR(6333, 12)/* PrimitiveId */,IR(0, 0),IR(6, 6),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {8,IR(0, 0),IR(6423, 13)/* InvocationId */,IR(0, 0),IR(12, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {9,IR(0, 0),IR(6436, 6)/* Layer */,IR(0, 0),IR(14, 5),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {10,IR(0, 0),IR(6482, 14)/* ViewportIndex */,IR(0, 0),IR(19, 5),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {11,IR(0, 0),IR(6530, 15)/* TessLevelOuter */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {12,IR(0, 0),IR(6545, 15)/* TessLevelInner */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {13,IR(0, 0),IR(6560, 10)/* TessCoord */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {14,IR(0, 0),IR(6570, 14)/* PatchVertices */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {15,IR(0, 0),IR(6584, 10)/* FragCoord */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {16,IR(0, 0),IR(6594, 11)/* PointCoord */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {17,IR(0, 0),IR(6605, 12)/* FrontFacing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {18,IR(0, 0),IR(6617, 9)/* SampleId */,IR(0, 0),IR(25, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {19,IR(0, 0),IR(6644, 15)/* SamplePosition */,IR(0, 0),IR(25, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {20,IR(0, 0),IR(6659, 11)/* SampleMask */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {22,IR(0, 0),IR(6670, 10)/* FragDepth */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {23,IR(0, 0),IR(6680, 17)/* HelperInvocation */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {24,IR(0, 0),IR(6697, 14)/* NumWorkgroups */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {25,IR(0, 0),IR(6711, 14)/* WorkgroupSize */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {26,IR(0, 0),IR(6725, 12)/* WorkgroupId */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {27,IR(0, 0),IR(6737, 18)/* LocalInvocationId */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {28,IR(0, 0),IR(6755, 19)/* GlobalInvocationId */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {29,IR(0, 0),IR(6774, 21)/* LocalInvocationIndex */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {30,IR(0, 0),IR(6795, 8)/* WorkDim */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {31,IR(0, 0),IR(6803, 11)/* GlobalSize */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {32,IR(0, 0),IR(6814, 22)/* EnqueuedWorkgroupSize */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {33,IR(0, 0),IR(6836, 13)/* GlobalOffset */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {34,IR(0, 0),IR(6849, 15)/* GlobalLinearId */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {36,IR(0, 0),IR(6864, 13)/* SubgroupSize */,IR(0, 0),IR(26, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {37,IR(0, 0),IR(6911, 16)/* SubgroupMaxSize */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {38,IR(0, 0),IR(6927, 13)/* NumSubgroups */,IR(0, 0),IR(29, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {39,IR(0, 0),IR(6940, 21)/* NumEnqueuedSubgroups */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {40,IR(0, 0),IR(6961, 11)/* SubgroupId */,IR(0, 0),IR(29, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {41,IR(0, 0),IR(6972, 26)/* SubgroupLocalInvocationId */,IR(0, 0),IR(26, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {42,IR(0, 0),IR(6998, 12)/* VertexIndex */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {43,IR(0, 0),IR(7010, 14)/* InstanceIndex */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4160,IR(0, 0),IR(7024, 10)/* CoreIDARM */,IR(0, 0),IR(31, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4161,IR(0, 0),IR(7050, 13)/* CoreCountARM */,IR(0, 0),IR(31, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4162,IR(0, 0),IR(7063, 13)/* CoreMaxIDARM */,IR(0, 0),IR(31, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4163,IR(0, 0),IR(7076, 10)/* WarpIDARM */,IR(0, 0),IR(31, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4164,IR(0, 0),IR(7086, 13)/* WarpMaxIDARM */,IR(0, 0),IR(31, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4416,IR(0, 0),IR(7099, 15)/* SubgroupEqMask */,IR(1, 1),IR(32, 2),IR(2, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4417,IR(0, 0),IR(7154, 15)/* SubgroupGeMask */,IR(2, 1),IR(32, 2),IR(2, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4418,IR(0, 0),IR(7187, 15)/* SubgroupGtMask */,IR(3, 1),IR(32, 2),IR(2, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4419,IR(0, 0),IR(7220, 15)/* SubgroupLeMask */,IR(4, 1),IR(32, 2),IR(2, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4420,IR(0, 0),IR(7253, 15)/* SubgroupLtMask */,IR(5, 1),IR(32, 2),IR(2, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4424,IR(0, 0),IR(7286, 11)/* BaseVertex */,IR(0, 0),IR(34, 1),IR(3, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4425,IR(0, 0),IR(7312, 13)/* BaseInstance */,IR(0, 0),IR(34, 1),IR(3, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4426,IR(0, 0),IR(7325, 10)/* DrawIndex */,IR(0, 0),IR(35, 3),IR(4, 3),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4432,IR(0, 0),IR(7335, 24)/* PrimitiveShadingRateKHR */,IR(0, 0),IR(38, 1),IR(7, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4438,IR(0, 0),IR(7382, 12)/* DeviceIndex */,IR(0, 0),IR(39, 1),IR(8, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4440,IR(0, 0),IR(7406, 10)/* ViewIndex */,IR(0, 0),IR(40, 1),IR(9, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4444,IR(0, 0),IR(7426, 15)/* ShadingRateKHR */,IR(0, 0),IR(38, 1),IR(7, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4492,IR(0, 0),IR(7441, 15)/* TileOffsetQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4493,IR(0, 0),IR(7472, 18)/* TileDimensionQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4494,IR(0, 0),IR(7490, 18)/* TileApronSizeQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4992,IR(0, 0),IR(7508, 20)/* BaryCoordNoPerspAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4993,IR(0, 0),IR(7528, 28)/* BaryCoordNoPerspCentroidAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4994,IR(0, 0),IR(7556, 26)/* BaryCoordNoPerspSampleAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4995,IR(0, 0),IR(7582, 19)/* BaryCoordSmoothAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4996,IR(0, 0),IR(7601, 27)/* BaryCoordSmoothCentroidAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4997,IR(0, 0),IR(7628, 25)/* BaryCoordSmoothSampleAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {4998,IR(0, 0),IR(7653, 22)/* BaryCoordPullModelAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5014,IR(0, 0),IR(7675, 18)/* FragStencilRefEXT */,IR(0, 0),IR(42, 1),IR(11, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5021,IR(0, 0),IR(7710, 29)/* RemainingRecursionLevelsAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5073,IR(0, 0),IR(7757, 16)/* ShaderIndexAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5122,IR(0, 0),IR(7773, 15)/* SamplerHeapEXT */,IR(0, 0),IR(44, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5123,IR(0, 0),IR(7806, 16)/* ResourceHeapEXT */,IR(0, 0),IR(44, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5190,IR(0, 0),IR(7822, 21)/* HitInstanceLevelAMDX */,IR(0, 0),IR(45, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5253,IR(0, 0),IR(7889, 15)/* ViewportMaskNV */,IR(0, 0),IR(46, 2),IR(12, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5257,IR(0, 0),IR(7925, 20)/* SecondaryPositionNV */,IR(0, 0),IR(48, 1),IR(14, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5258,IR(0, 0),IR(7964, 24)/* SecondaryViewportMaskNV */,IR(0, 0),IR(48, 1),IR(14, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5261,IR(0, 0),IR(7988, 18)/* PositionPerViewNV */,IR(0, 0),IR(49, 2),IR(15, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5262,IR(0, 0),IR(8026, 22)/* ViewportMaskPerViewNV */,IR(0, 0),IR(49, 2),IR(15, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5264,IR(0, 0),IR(8048, 16)/* FullyCoveredEXT */,IR(0, 0),IR(51, 1),IR(17, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5274,IR(0, 0),IR(8088, 12)/* TaskCountNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5275,IR(0, 0),IR(8100, 17)/* PrimitiveCountNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5276,IR(0, 0),IR(8117, 19)/* PrimitiveIndicesNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5277,IR(0, 0),IR(8136, 22)/* ClipDistancePerViewNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5278,IR(0, 0),IR(8158, 22)/* CullDistancePerViewNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5279,IR(0, 0),IR(8180, 15)/* LayerPerViewNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5280,IR(0, 0),IR(8195, 16)/* MeshViewCountNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5281,IR(0, 0),IR(8211, 18)/* MeshViewIndicesNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5286,IR(0, 0),IR(8229, 13)/* BaryCoordKHR */,IR(6, 1),IR(53, 1),IR(19, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5287,IR(0, 0),IR(8277, 20)/* BaryCoordNoPerspKHR */,IR(7, 1),IR(53, 1),IR(19, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5292,IR(0, 0),IR(8316, 12)/* FragSizeEXT */,IR(8, 1),IR(54, 1),IR(21, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5293,IR(0, 0),IR(8362, 23)/* FragInvocationCountEXT */,IR(9, 1),IR(54, 1),IR(21, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5294,IR(0, 0),IR(8407, 25)/* PrimitivePointIndicesEXT */,IR(0, 0),IR(55, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5295,IR(0, 0),IR(8432, 24)/* PrimitiveLineIndicesEXT */,IR(0, 0),IR(55, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5296,IR(0, 0),IR(8456, 28)/* PrimitiveTriangleIndicesEXT */,IR(0, 0),IR(55, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5299,IR(0, 0),IR(8484, 17)/* CullPrimitiveEXT */,IR(0, 0),IR(55, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5319,IR(0, 0),IR(8501, 12)/* LaunchIdKHR */,IR(10, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5320,IR(0, 0),IR(8524, 14)/* LaunchSizeKHR */,IR(11, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5321,IR(0, 0),IR(8551, 18)/* WorldRayOriginKHR */,IR(12, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5322,IR(0, 0),IR(8586, 21)/* WorldRayDirectionKHR */,IR(13, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5323,IR(0, 0),IR(8627, 19)/* ObjectRayOriginKHR */,IR(14, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5324,IR(0, 0),IR(8664, 22)/* ObjectRayDirectionKHR */,IR(15, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5325,IR(0, 0),IR(8707, 11)/* RayTminKHR */,IR(16, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5326,IR(0, 0),IR(8728, 11)/* RayTmaxKHR */,IR(17, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5327,IR(0, 0),IR(8749, 23)/* InstanceCustomIndexKHR */,IR(18, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5330,IR(0, 0),IR(8794, 17)/* ObjectToWorldKHR */,IR(19, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5331,IR(0, 0),IR(8827, 17)/* WorldToObjectKHR */,IR(20, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5332,IR(0, 0),IR(8860, 7)/* HitTNV */,IR(0, 0),IR(58, 1),IR(26, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5333,IR(0, 0),IR(8867, 11)/* HitKindKHR */,IR(21, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5334,IR(0, 0),IR(8888, 17)/* CurrentRayTimeNV */,IR(0, 0),IR(59, 1),IR(27, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5335,IR(0, 0),IR(8928, 30)/* HitTriangleVertexPositionsKHR */,IR(0, 0),IR(60, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5337,IR(0, 0),IR(8985, 34)/* HitMicroTriangleVertexPositionsNV */,IR(0, 0),IR(61, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5344,IR(0, 0),IR(9052, 37)/* HitMicroTriangleVertexBarycentricsNV */,IR(0, 0),IR(61, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5351,IR(0, 0),IR(9089, 20)/* IncomingRayFlagsKHR */,IR(22, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5352,IR(0, 0),IR(9128, 20)/* RayGeometryIndexKHR */,IR(0, 0),IR(62, 1),IR(28, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5359,IR(0, 0),IR(9148, 14)/* HitIsSphereNV */,IR(0, 0),IR(63, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5360,IR(0, 0),IR(9190, 11)/* HitIsLSSNV */,IR(0, 0),IR(64, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5361,IR(0, 0),IR(9240, 20)/* HitSpherePositionNV */,IR(0, 0),IR(63, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5374,IR(0, 0),IR(9260, 13)/* WarpsPerSMNV */,IR(0, 0),IR(65, 1),IR(30, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5375,IR(0, 0),IR(9292, 10)/* SMCountNV */,IR(0, 0),IR(65, 1),IR(30, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5376,IR(0, 0),IR(9302, 9)/* WarpIDNV */,IR(0, 0),IR(65, 1),IR(30, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5377,IR(0, 0),IR(9311, 7)/* SMIDNV */,IR(0, 0),IR(65, 1),IR(30, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5396,IR(0, 0),IR(9318, 18)/* HitLSSPositionsNV */,IR(0, 0),IR(64, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5405,IR(0, 0),IR(9336, 34)/* HitKindFrontFacingMicroTriangleNV */,IR(0, 0),IR(61, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5406,IR(0, 0),IR(9370, 33)/* HitKindBackFacingMicroTriangleNV */,IR(0, 0),IR(61, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5420,IR(0, 0),IR(9403, 18)/* HitSphereRadiusNV */,IR(0, 0),IR(63, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5421,IR(0, 0),IR(9421, 14)/* HitLSSRadiiNV */,IR(0, 0),IR(64, 1),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {5436,IR(0, 0),IR(9435, 12)/* ClusterIDNV */,IR(0, 0),IR(66, 1),IR(31, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {6021,IR(0, 0),IR(9488, 12)/* CullMaskKHR */,IR(0, 0),IR(67, 1),IR(32, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {6186,IR(0, 0),IR(9515, 33)/* DeviceBarrierExecutionValidINTEL */,IR(23, 1),IR(68, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_BUILT_IN
  {0,IR(0, 0),IR(9591, 7)/* Matrix */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {1,IR(0, 0),IR(6270, 7)/* Shader */,IR(0, 0),IR(69, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {2,IR(0, 0),IR(6345, 9)/* Geometry */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {3,IR(0, 0),IR(6354, 13)/* Tessellation */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4,IR(0, 0),IR(6158, 10)/* Addresses */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5,IR(0, 0),IR(9598, 8)/* Linkage */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6,IR(0, 0),IR(6112, 7)/* Kernel */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {7,IR(0, 0),IR(9606, 9)/* Vector16 */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {8,IR(0, 0),IR(9615, 14)/* Float16Buffer */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {9,IR(0, 0),IR(9629, 8)/* Float16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {10,IR(0, 0),IR(9637, 8)/* Float64 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {11,IR(0, 0),IR(9645, 6)/* Int64 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {12,IR(0, 0),IR(9651, 13)/* Int64Atomics */,IR(0, 0),IR(70, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {13,IR(0, 0),IR(9664, 11)/* ImageBasic */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {14,IR(0, 0),IR(9675, 15)/* ImageReadWrite */,IR(0, 0),IR(71, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {15,IR(0, 0),IR(9690, 12)/* ImageMipmap */,IR(0, 0),IR(71, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {17,IR(0, 0),IR(9702, 6)/* Pipes */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {18,IR(0, 0),IR(9708, 7)/* Groups */,IR(0, 0),IR(1, 0),IR(33, 1),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {19,IR(0, 0),IR(9715, 14)/* DeviceEnqueue */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {20,IR(0, 0),IR(9729, 15)/* LiteralSampler */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {21,IR(0, 0),IR(9744, 14)/* AtomicStorage */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {22,IR(0, 0),IR(9758, 6)/* Int16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {23,IR(0, 0),IR(9764, 22)/* TessellationPointSize */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {24,IR(0, 0),IR(9786, 18)/* GeometryPointSize */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {25,IR(0, 0),IR(9804, 20)/* ImageGatherExtended */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {27,IR(0, 0),IR(9824, 24)/* StorageImageMultisample */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {28,IR(0, 0),IR(9848, 34)/* UniformBufferArrayDynamicIndexing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {29,IR(0, 0),IR(9882, 33)/* SampledImageArrayDynamicIndexing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {30,IR(0, 0),IR(9915, 34)/* StorageBufferArrayDynamicIndexing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {31,IR(0, 0),IR(9949, 33)/* StorageImageArrayDynamicIndexing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {32,IR(0, 0),IR(6287, 13)/* ClipDistance */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {33,IR(0, 0),IR(6300, 13)/* CullDistance */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {34,IR(0, 0),IR(9982, 15)/* ImageCubeArray */,IR(0, 0),IR(73, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {35,IR(0, 0),IR(6626, 18)/* SampleRateShading */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {36,IR(0, 0),IR(10014, 10)/* ImageRect */,IR(0, 0),IR(74, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {37,IR(0, 0),IR(10024, 12)/* SampledRect */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {38,IR(0, 0),IR(10036, 15)/* GenericPointer */,IR(0, 0),IR(1, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {39,IR(0, 0),IR(10051, 5)/* Int8 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {40,IR(0, 0),IR(10056, 16)/* InputAttachment */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {41,IR(0, 0),IR(10072, 16)/* SparseResidency */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {42,IR(0, 0),IR(10088, 7)/* MinLod */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {43,IR(0, 0),IR(10095, 10)/* Sampled1D */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {44,IR(0, 0),IR(10105, 8)/* Image1D */,IR(0, 0),IR(75, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {45,IR(0, 0),IR(9997, 17)/* SampledCubeArray */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {46,IR(0, 0),IR(10113, 14)/* SampledBuffer */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {47,IR(0, 0),IR(10127, 12)/* ImageBuffer */,IR(0, 0),IR(76, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {48,IR(0, 0),IR(10139, 13)/* ImageMSArray */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {49,IR(0, 0),IR(10152, 28)/* StorageImageExtendedFormats */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {50,IR(0, 0),IR(10180, 11)/* ImageQuery */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {51,IR(0, 0),IR(10191, 18)/* DerivativeControl */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {52,IR(0, 0),IR(10209, 22)/* InterpolationFunction */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {53,IR(0, 0),IR(10231, 18)/* TransformFeedback */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {54,IR(0, 0),IR(10249, 16)/* GeometryStreams */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {55,IR(0, 0),IR(10265, 30)/* StorageImageReadWithoutFormat */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {56,IR(0, 0),IR(10295, 31)/* StorageImageWriteWithoutFormat */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {57,IR(0, 0),IR(6496, 14)/* MultiViewport */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {58,IR(0, 0),IR(10326, 17)/* SubgroupDispatch */,IR(0, 0),IR(77, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {59,IR(0, 0),IR(10343, 13)/* NamedBarrier */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {60,IR(0, 0),IR(10356, 12)/* PipeStorage */,IR(0, 0),IR(78, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {61,IR(0, 0),IR(6877, 16)/* GroupNonUniform */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {62,IR(0, 0),IR(10368, 20)/* GroupNonUniformVote */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {63,IR(0, 0),IR(10388, 26)/* GroupNonUniformArithmetic */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {64,IR(0, 0),IR(7132, 22)/* GroupNonUniformBallot */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {65,IR(0, 0),IR(10414, 23)/* GroupNonUniformShuffle */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {66,IR(0, 0),IR(10437, 31)/* GroupNonUniformShuffleRelative */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {67,IR(0, 0),IR(10468, 25)/* GroupNonUniformClustered */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {68,IR(0, 0),IR(10493, 20)/* GroupNonUniformQuad */,IR(0, 0),IR(79, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {69,IR(0, 0),IR(6442, 12)/* ShaderLayer */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {70,IR(0, 0),IR(6510, 20)/* ShaderViewportIndex */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {71,IR(0, 0),IR(10513, 18)/* UniformDecoration */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4165,IR(0, 0),IR(7034, 16)/* CoreBuiltinsARM */,IR(0, 0),IR(1, 0),IR(34, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4166,IR(0, 0),IR(10531, 28)/* TileImageColorReadAccessEXT */,IR(0, 0),IR(1, 0),IR(35, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4167,IR(0, 0),IR(10559, 28)/* TileImageDepthReadAccessEXT */,IR(0, 0),IR(1, 0),IR(35, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4168,IR(0, 0),IR(10587, 30)/* TileImageStencilReadAccessEXT */,IR(0, 0),IR(1, 0),IR(35, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4174,IR(0, 0),IR(10617, 11)/* TensorsARM */,IR(0, 0),IR(1, 0),IR(36, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4175,IR(0, 0),IR(10628, 37)/* StorageTensorArrayDynamicIndexingARM */,IR(0, 0),IR(1, 0),IR(36, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4176,IR(0, 0),IR(10665, 40)/* StorageTensorArrayNonUniformIndexingARM */,IR(0, 0),IR(1, 0),IR(36, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4191,IR(0, 0),IR(10705, 9)/* GraphARM */,IR(0, 0),IR(1, 0),IR(37, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4201,IR(0, 0),IR(10714, 28)/* CooperativeMatrixLayoutsARM */,IR(0, 0),IR(1, 0),IR(38, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4212,IR(0, 0),IR(10742, 10)/* Float8EXT */,IR(0, 0),IR(1, 0),IR(39, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4213,IR(0, 0),IR(10752, 27)/* Float8CooperativeMatrixEXT */,IR(0, 0),IR(80, 2),IR(39, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4228,IR(0, 0),IR(10800, 10)/* Float6EXT */,IR(0, 0),IR(1, 0),IR(40, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4229,IR(0, 0),IR(10810, 10)/* Float4EXT */,IR(0, 0),IR(1, 0),IR(40, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4230,IR(0, 0),IR(10820, 22)/* Float8UnsignedE8M0EXT */,IR(0, 0),IR(1, 0),IR(40, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4231,IR(0, 0),IR(10842, 10)/* MXInt8EXT */,IR(0, 0),IR(1, 0),IR(40, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4232,IR(0, 0),IR(10852, 18)/* BitcastExtractEXT */,IR(0, 0),IR(1, 0),IR(40, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4422,IR(0, 0),IR(7359, 23)/* FragmentShadingRateKHR */,IR(0, 0),IR(3, 1),IR(7, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4423,IR(0, 0),IR(6893, 18)/* SubgroupBallotKHR */,IR(0, 0),IR(1, 0),IR(2, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4427,IR(0, 0),IR(7297, 15)/* DrawParameters */,IR(0, 0),IR(3, 1),IR(3, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4428,IR(0, 0),IR(10870, 33)/* WorkgroupMemoryExplicitLayoutKHR */,IR(0, 0),IR(3, 1),IR(41, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4429,IR(0, 0),IR(10903, 43)/* WorkgroupMemoryExplicitLayout8BitAccessKHR */,IR(0, 0),IR(82, 1),IR(41, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4430,IR(0, 0),IR(10946, 44)/* WorkgroupMemoryExplicitLayout16BitAccessKHR */,IR(0, 0),IR(82, 1),IR(41, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4431,IR(0, 0),IR(10990, 16)/* SubgroupVoteKHR */,IR(0, 0),IR(1, 0),IR(42, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4433,IR(0, 0),IR(11006, 25)/* StorageBuffer16BitAccess */,IR(24, 1),IR(1, 0),IR(43, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4434,IR(0, 0),IR(11059, 35)/* UniformAndStorageBuffer16BitAccess */,IR(25, 1),IR(83, 1),IR(43, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4435,IR(0, 0),IR(11111, 22)/* StoragePushConstant16 */,IR(0, 0),IR(1, 0),IR(43, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4436,IR(0, 0),IR(11133, 21)/* StorageInputOutput16 */,IR(0, 0),IR(1, 0),IR(43, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4437,IR(0, 0),IR(7394, 12)/* DeviceGroup */,IR(0, 0),IR(1, 0),IR(8, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4439,IR(0, 0),IR(7416, 10)/* MultiView */,IR(0, 0),IR(3, 1),IR(9, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4441,IR(0, 0),IR(11154, 30)/* VariablePointersStorageBuffer */,IR(0, 0),IR(3, 1),IR(44, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4442,IR(0, 0),IR(11184, 17)/* VariablePointers */,IR(0, 0),IR(84, 1),IR(44, 1),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4445,IR(0, 0),IR(11201, 17)/* AtomicStorageOps */,IR(0, 0),IR(85, 1),IR(45, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4447,IR(0, 0),IR(11218, 28)/* SampleMaskPostDepthCoverage */,IR(0, 0),IR(1, 0),IR(46, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4448,IR(0, 0),IR(11246, 24)/* StorageBuffer8BitAccess */,IR(0, 0),IR(1, 0),IR(47, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4449,IR(0, 0),IR(11270, 34)/* UniformAndStorageBuffer8BitAccess */,IR(0, 0),IR(86, 1),IR(47, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4450,IR(0, 0),IR(11304, 21)/* StoragePushConstant8 */,IR(0, 0),IR(1, 0),IR(47, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4464,IR(0, 0),IR(11325, 15)/* DenormPreserve */,IR(0, 0),IR(1, 0),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4465,IR(0, 0),IR(11340, 18)/* DenormFlushToZero */,IR(0, 0),IR(1, 0),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4466,IR(0, 0),IR(11358, 25)/* SignedZeroInfNanPreserve */,IR(0, 0),IR(1, 0),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4467,IR(0, 0),IR(11383, 16)/* RoundingModeRTE */,IR(0, 0),IR(1, 0),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4468,IR(0, 0),IR(11399, 16)/* RoundingModeRTZ */,IR(0, 0),IR(1, 0),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4471,IR(0, 0),IR(11415, 23)/* RayQueryProvisionalKHR */,IR(0, 0),IR(3, 1),IR(49, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4472,IR(0, 0),IR(11438, 12)/* RayQueryKHR */,IR(0, 0),IR(3, 1),IR(49, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4473,IR(0, 0),IR(11450, 19)/* UntypedPointersKHR */,IR(0, 0),IR(1, 0),IR(50, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4478,IR(0, 0),IR(11469, 32)/* RayTraversalPrimitiveCullingKHR */,IR(0, 0),IR(87, 2),IR(51, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4479,IR(0, 0),IR(6380, 14)/* RayTracingKHR */,IR(0, 0),IR(3, 1),IR(28, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4484,IR(0, 0),IR(11501, 26)/* TextureSampleWeightedQCOM */,IR(0, 0),IR(1, 0),IR(53, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4485,IR(0, 0),IR(11527, 21)/* TextureBoxFilterQCOM */,IR(0, 0),IR(1, 0),IR(53, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4486,IR(0, 0),IR(11548, 22)/* TextureBlockMatchQCOM */,IR(0, 0),IR(1, 0),IR(53, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4495,IR(0, 0),IR(7456, 16)/* TileShadingQCOM */,IR(0, 0),IR(3, 1),IR(54, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4496,IR(0, 0),IR(11570, 32)/* CooperativeMatrixConversionQCOM */,IR(0, 0),IR(89, 1),IR(55, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4498,IR(0, 0),IR(11602, 23)/* TextureBlockMatch2QCOM */,IR(0, 0),IR(1, 0),IR(56, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4504,IR(0, 0),IR(11625, 19)/* BFloat16MulAddQCOM */,IR(0, 0),IR(1, 0),IR(57, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4506,IR(0, 0),IR(11644, 17)/* SubgroupSizeQCOM */,IR(0, 0),IR(1, 0),IR(58, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4539,IR(0, 0),IR(11661, 23)/* MultipleWaitQueuesQCOM */,IR(0, 0),IR(1, 0),IR(59, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4543,IR(0, 0),IR(11684, 22)/* ImageGatherLinearQCOM */,IR(0, 0),IR(1, 0),IR(60, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {4544,IR(0, 0),IR(11706, 29)/* ImageGatherExtendedModesQCOM */,IR(0, 0),IR(1, 0),IR(60, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5008,IR(0, 0),IR(11735, 16)/* Float16ImageAMD */,IR(0, 0),IR(3, 1),IR(61, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5009,IR(0, 0),IR(11751, 22)/* ImageGatherBiasLodAMD */,IR(0, 0),IR(3, 1),IR(62, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5010,IR(0, 0),IR(11773, 16)/* FragmentMaskAMD */,IR(0, 0),IR(3, 1),IR(63, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5013,IR(0, 0),IR(7693, 17)/* StencilExportEXT */,IR(0, 0),IR(3, 1),IR(11, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5015,IR(0, 0),IR(11789, 21)/* ImageReadWriteLodAMD */,IR(0, 0),IR(3, 1),IR(64, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5016,IR(0, 0),IR(11810, 14)/* Int64ImageEXT */,IR(0, 0),IR(70, 1),IR(65, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5055,IR(0, 0),IR(11824, 15)/* ShaderClockKHR */,IR(0, 0),IR(1, 0),IR(66, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5067,IR(0, 0),IR(7739, 18)/* ShaderEnqueueAMDX */,IR(0, 0),IR(3, 1),IR(67, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5087,IR(0, 0),IR(11839, 15)/* QuadControlKHR */,IR(0, 0),IR(1, 0),IR(68, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5112,IR(0, 0),IR(11854, 14)/* Int4TypeINTEL */,IR(0, 0),IR(1, 0),IR(69, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5114,IR(0, 0),IR(11868, 27)/* Int4CooperativeMatrixINTEL */,IR(0, 0),IR(90, 2),IR(69, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5116,IR(0, 0),IR(11895, 16)/* BFloat16TypeKHR */,IR(0, 0),IR(1, 0),IR(70, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5117,IR(0, 0),IR(11911, 22)/* BFloat16DotProductKHR */,IR(0, 0),IR(92, 1),IR(70, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5118,IR(0, 0),IR(11933, 29)/* BFloat16CooperativeMatrixKHR */,IR(0, 0),IR(93, 2),IR(70, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5120,IR(0, 0),IR(11962, 9)/* AbortKHR */,IR(0, 0),IR(1, 0),IR(71, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5128,IR(0, 0),IR(7788, 18)/* DescriptorHeapEXT */,IR(0, 0),IR(95, 1),IR(72, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5146,IR(0, 0),IR(11971, 16)/* ConstantDataKHR */,IR(0, 0),IR(1, 0),IR(73, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5156,IR(0, 0),IR(11987, 16)/* PoisonFreezeKHR */,IR(0, 0),IR(1, 0),IR(74, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5181,IR(0, 0),IR(12003, 15)/* WeakLinkageAMD */,IR(0, 0),IR(96, 1),IR(75, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5191,IR(0, 0),IR(7843, 46)/* RayTracingMultiLevelAccelerationStructureAMDX */,IR(0, 0),IR(62, 1),IR(76, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5192,IR(0, 0),IR(12018, 44)/* RayQueryMultiLevelAccelerationStructureAMDX */,IR(0, 0),IR(97, 1),IR(76, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5249,IR(0, 0),IR(12062, 29)/* SampleMaskOverrideCoverageNV */,IR(0, 0),IR(25, 1),IR(77, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5251,IR(0, 0),IR(12091, 28)/* GeometryShaderPassthroughNV */,IR(0, 0),IR(72, 1),IR(78, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5254,IR(0, 0),IR(6454, 28)/* ShaderViewportIndexLayerEXT */,IR(26, 1),IR(98, 1),IR(79, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5255,IR(0, 0),IR(7904, 21)/* ShaderViewportMaskNV */,IR(0, 0),IR(99, 1),IR(81, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5259,IR(0, 0),IR(7945, 19)/* ShaderStereoViewNV */,IR(0, 0),IR(100, 1),IR(14, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5260,IR(0, 0),IR(8006, 20)/* PerViewAttributesNV */,IR(0, 0),IR(40, 1),IR(82, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5265,IR(0, 0),IR(8064, 24)/* FragmentFullyCoveredEXT */,IR(0, 0),IR(3, 1),IR(17, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5266,IR(0, 0),IR(6394, 14)/* MeshShadingNV */,IR(0, 0),IR(3, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5282,IR(0, 0),IR(12146, 17)/* ImageFootprintNV */,IR(0, 0),IR(1, 0),IR(83, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5283,IR(0, 0),IR(6408, 15)/* MeshShadingEXT */,IR(0, 0),IR(3, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5284,IR(0, 0),IR(8254, 23)/* FragmentBarycentricKHR */,IR(27, 1),IR(1, 0),IR(19, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5288,IR(0, 0),IR(12185, 31)/* ComputeDerivativeGroupQuadsKHR */,IR(28, 1),IR(3, 1),IR(84, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5291,IR(0, 0),IR(8343, 19)/* FragmentDensityEXT */,IR(29, 1),IR(3, 1),IR(21, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5297,IR(0, 0),IR(12260, 30)/* GroupNonUniformPartitionedEXT */,IR(30, 1),IR(1, 0),IR(86, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5301,IR(0, 0),IR(12319, 17)/* ShaderNonUniform */,IR(31, 1),IR(3, 1),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5302,IR(0, 0),IR(12356, 23)/* RuntimeDescriptorArray */,IR(32, 1),IR(3, 1),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5303,IR(0, 0),IR(12405, 36)/* InputAttachmentArrayDynamicIndexing */,IR(33, 1),IR(101, 1),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5304,IR(0, 0),IR(12480, 39)/* UniformTexelBufferArrayDynamicIndexing */,IR(34, 1),IR(76, 1),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5305,IR(0, 0),IR(12561, 39)/* StorageTexelBufferArrayDynamicIndexing */,IR(35, 1),IR(102, 1),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5306,IR(0, 0),IR(12642, 37)/* UniformBufferArrayNonUniformIndexing */,IR(36, 1),IR(103, 1),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5307,IR(0, 0),IR(12719, 36)/* SampledImageArrayNonUniformIndexing */,IR(37, 1),IR(103, 1),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5308,IR(0, 0),IR(12794, 37)/* StorageBufferArrayNonUniformIndexing */,IR(38, 1),IR(103, 1),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5309,IR(0, 0),IR(12871, 36)/* StorageImageArrayNonUniformIndexing */,IR(39, 1),IR(103, 1),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5310,IR(0, 0),IR(12946, 39)/* InputAttachmentArrayNonUniformIndexing */,IR(40, 1),IR(104, 2),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5311,IR(0, 0),IR(13027, 42)/* UniformTexelBufferArrayNonUniformIndexing */,IR(41, 1),IR(106, 2),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5312,IR(0, 0),IR(13114, 42)/* StorageTexelBufferArrayNonUniformIndexing */,IR(42, 1),IR(108, 2),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5336,IR(0, 0),IR(8958, 27)/* RayTracingPositionFetchKHR */,IR(0, 0),IR(3, 1),IR(89, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5340,IR(0, 0),IR(6367, 13)/* RayTracingNV */,IR(0, 0),IR(3, 1),IR(26, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5341,IR(0, 0),IR(8905, 23)/* RayTracingMotionBlurNV */,IR(0, 0),IR(3, 1),IR(27, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5345,IR(0, 0),IR(13201, 18)/* VulkanMemoryModel */,IR(43, 1),IR(1, 0),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5346,IR(0, 0),IR(13240, 29)/* VulkanMemoryModelDeviceScope */,IR(44, 1),IR(1, 0),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5347,IR(0, 0),IR(6230, 31)/* PhysicalStorageBufferAddresses */,IR(45, 1),IR(3, 1),IR(0, 2),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5350,IR(0, 0),IR(13335, 32)/* ComputeDerivativeGroupLinearKHR */,IR(46, 1),IR(3, 1),IR(84, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5353,IR(0, 0),IR(13398, 25)/* RayTracingProvisionalKHR */,IR(0, 0),IR(3, 1),IR(28, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5357,IR(0, 0),IR(13423, 20)/* CooperativeMatrixNV */,IR(0, 0),IR(3, 1),IR(91, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5363,IR(0, 0),IR(13443, 33)/* FragmentShaderSampleInterlockEXT */,IR(0, 0),IR(3, 1),IR(92, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5372,IR(0, 0),IR(13476, 38)/* FragmentShaderShadingRateInterlockEXT */,IR(0, 0),IR(3, 1),IR(92, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5373,IR(0, 0),IR(9273, 19)/* ShaderSMBuiltinsNV */,IR(0, 0),IR(3, 1),IR(30, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5378,IR(0, 0),IR(13514, 32)/* FragmentShaderPixelInterlockEXT */,IR(0, 0),IR(3, 1),IR(92, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5379,IR(0, 0),IR(13546, 25)/* DemoteToHelperInvocation */,IR(47, 1),IR(3, 1),IR(93, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5380,IR(0, 0),IR(13599, 23)/* DisplacementMicromapNV */,IR(0, 0),IR(3, 1),IR(94, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5381,IR(0, 0),IR(13622, 29)/* RayTracingOpacityMicromapKHR */,IR(48, 1),IR(3, 1),IR(95, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5383,IR(0, 0),IR(13680, 26)/* ShaderInvocationReorderNV */,IR(0, 0),IR(62, 1),IR(97, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5388,IR(0, 0),IR(13706, 27)/* ShaderInvocationReorderEXT */,IR(0, 0),IR(62, 1),IR(98, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5390,IR(0, 0),IR(13733, 18)/* BindlessTextureNV */,IR(0, 0),IR(1, 0),IR(99, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5391,IR(0, 0),IR(13751, 25)/* RayQueryPositionFetchKHR */,IR(0, 0),IR(3, 1),IR(89, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5394,IR(0, 0),IR(13776, 20)/* CooperativeVectorNV */,IR(0, 0),IR(1, 0),IR(100, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5404,IR(0, 0),IR(13796, 22)/* AtomicFloat16VectorNV */,IR(0, 0),IR(1, 0),IR(101, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5409,IR(0, 0),IR(9019, 33)/* RayTracingDisplacementMicromapNV */,IR(0, 0),IR(62, 1),IR(94, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5414,IR(0, 0),IR(13818, 18)/* RawAccessChainsNV */,IR(0, 0),IR(1, 0),IR(102, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5418,IR(0, 0),IR(9162, 28)/* RayTracingSpheresGeometryNV */,IR(0, 0),IR(1, 0),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5419,IR(0, 0),IR(9201, 39)/* RayTracingLinearSweptSpheresGeometryNV */,IR(0, 0),IR(1, 0),IR(29, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5423,IR(0, 0),IR(13836, 20)/* PushConstantBanksNV */,IR(0, 0),IR(3, 1),IR(103, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5425,IR(0, 0),IR(13856, 14)/* LongVectorEXT */,IR(0, 0),IR(1, 0),IR(104, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5426,IR(0, 0),IR(13870, 23)/* Shader64BitIndexingEXT */,IR(0, 0),IR(1, 0),IR(105, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5429,IR(0, 0),IR(13893, 32)/* CooperativeMatrixConversionsEXT */,IR(0, 0),IR(1, 0),IR(106, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5430,IR(0, 0),IR(13925, 31)/* CooperativeMatrixReductionsEXT */,IR(49, 1),IR(1, 0),IR(107, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5431,IR(0, 0),IR(13986, 31)/* CooperativeMatrixConversionsNV */,IR(0, 0),IR(1, 0),IR(109, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5432,IR(0, 0),IR(14017, 41)/* CooperativeMatrixPerElementOperationsEXT */,IR(50, 1),IR(1, 0),IR(107, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5433,IR(0, 0),IR(14098, 36)/* CooperativeMatrixTensorAddressingNV */,IR(0, 0),IR(1, 0),IR(109, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5434,IR(0, 0),IR(14134, 30)/* CooperativeMatrixBlockLoadsNV */,IR(0, 0),IR(1, 0),IR(109, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5435,IR(0, 0),IR(14164, 28)/* CooperativeVectorTrainingNV */,IR(0, 0),IR(1, 0),IR(100, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5437,IR(0, 0),IR(9447, 41)/* RayTracingClusterAccelerationStructureNV */,IR(0, 0),IR(62, 1),IR(31, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5438,IR(0, 0),IR(14192, 34)/* CooperativeMatrixGetCoordinateEXT */,IR(0, 0),IR(1, 0),IR(106, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5439,IR(0, 0),IR(14226, 19)/* TensorAddressingNV */,IR(0, 0),IR(1, 0),IR(110, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5447,IR(0, 0),IR(14245, 32)/* CooperativeMatrixDecodeVectorNV */,IR(0, 0),IR(110, 1),IR(111, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5568,IR(0, 0),IR(14277, 21)/* SubgroupShuffleINTEL */,IR(0, 0),IR(1, 0),IR(112, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5569,IR(0, 0),IR(14298, 27)/* SubgroupBufferBlockIOINTEL */,IR(0, 0),IR(1, 0),IR(112, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5570,IR(0, 0),IR(14325, 26)/* SubgroupImageBlockIOINTEL */,IR(0, 0),IR(1, 0),IR(112, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5579,IR(0, 0),IR(14351, 31)/* SubgroupImageMediaBlockIOINTEL */,IR(0, 0),IR(1, 0),IR(113, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5582,IR(0, 0),IR(14382, 21)/* RoundToInfinityINTEL */,IR(0, 0),IR(1, 0),IR(114, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5583,IR(0, 0),IR(14403, 23)/* FloatingPointModeINTEL */,IR(0, 0),IR(1, 0),IR(114, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5584,IR(0, 0),IR(14426, 23)/* IntegerFunctions2INTEL */,IR(0, 0),IR(1, 0),IR(115, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5603,IR(0, 0),IR(14449, 22)/* FunctionPointersINTEL */,IR(0, 0),IR(1, 0),IR(116, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5604,IR(0, 0),IR(14471, 24)/* IndirectReferencesINTEL */,IR(0, 0),IR(1, 0),IR(116, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5606,IR(0, 0),IR(14495, 9)/* AsmINTEL */,IR(0, 0),IR(1, 0),IR(117, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5612,IR(0, 0),IR(14504, 23)/* AtomicFloat32MinMaxEXT */,IR(0, 0),IR(1, 0),IR(118, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5613,IR(0, 0),IR(14527, 23)/* AtomicFloat64MinMaxEXT */,IR(0, 0),IR(1, 0),IR(118, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5616,IR(0, 0),IR(14550, 23)/* AtomicFloat16MinMaxEXT */,IR(0, 0),IR(1, 0),IR(118, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5617,IR(0, 0),IR(14573, 19)/* VectorComputeINTEL */,IR(0, 0),IR(111, 1),IR(119, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5619,IR(0, 0),IR(14592, 15)/* VectorAnyINTEL */,IR(0, 0),IR(1, 0),IR(119, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5629,IR(0, 0),IR(14607, 16)/* ExpectAssumeKHR */,IR(0, 0),IR(1, 0),IR(120, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5696,IR(0, 0),IR(14623, 33)/* SubgroupAvcMotionEstimationINTEL */,IR(0, 0),IR(1, 0),IR(121, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5697,IR(0, 0),IR(14656, 38)/* SubgroupAvcMotionEstimationIntraINTEL */,IR(0, 0),IR(1, 0),IR(121, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5698,IR(0, 0),IR(14694, 39)/* SubgroupAvcMotionEstimationChromaINTEL */,IR(0, 0),IR(1, 0),IR(121, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5817,IR(0, 0),IR(14733, 25)/* VariableLengthArrayINTEL */,IR(0, 0),IR(1, 0),IR(122, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5821,IR(0, 0),IR(14758, 26)/* FunctionFloatControlINTEL */,IR(0, 0),IR(1, 0),IR(114, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5824,IR(0, 0),IR(14784, 27)/* FPGAMemoryAttributesALTERA */,IR(51, 1),IR(1, 0),IR(123, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5837,IR(0, 0),IR(14837, 20)/* FPFastMathModeINTEL */,IR(0, 0),IR(0, 1),IR(125, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5844,IR(0, 0),IR(14857, 33)/* ArbitraryPrecisionIntegersALTERA */,IR(52, 1),IR(1, 0),IR(126, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5845,IR(0, 0),IR(14922, 38)/* ArbitraryPrecisionFloatingPointALTERA */,IR(53, 1),IR(1, 0),IR(128, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5886,IR(0, 0),IR(14997, 30)/* UnstructuredLoopControlsINTEL */,IR(0, 0),IR(1, 0),IR(130, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5888,IR(0, 0),IR(15027, 23)/* FPGALoopControlsALTERA */,IR(54, 1),IR(1, 0),IR(131, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5892,IR(0, 0),IR(15072, 22)/* KernelAttributesINTEL */,IR(0, 0),IR(1, 0),IR(133, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5897,IR(0, 0),IR(15094, 26)/* FPGAKernelAttributesINTEL */,IR(0, 0),IR(1, 0),IR(133, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5898,IR(0, 0),IR(15120, 25)/* FPGAMemoryAccessesALTERA */,IR(55, 1),IR(1, 0),IR(134, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5904,IR(0, 0),IR(15169, 28)/* FPGAClusterAttributesALTERA */,IR(56, 1),IR(1, 0),IR(136, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5906,IR(0, 0),IR(15224, 15)/* LoopFuseALTERA */,IR(57, 1),IR(1, 0),IR(138, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5908,IR(0, 0),IR(15253, 21)/* FPGADSPControlALTERA */,IR(58, 1),IR(1, 0),IR(140, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5910,IR(0, 0),IR(15294, 26)/* MemoryAccessAliasingINTEL */,IR(0, 0),IR(1, 0),IR(142, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5916,IR(0, 0),IR(15320, 41)/* FPGAInvocationPipeliningAttributesALTERA */,IR(59, 1),IR(1, 0),IR(143, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5920,IR(0, 0),IR(15401, 25)/* FPGABufferLocationALTERA */,IR(60, 1),IR(1, 0),IR(145, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5922,IR(0, 0),IR(15450, 35)/* ArbitraryPrecisionFixedPointALTERA */,IR(61, 1),IR(1, 0),IR(147, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5935,IR(0, 0),IR(15519, 24)/* USMStorageClassesALTERA */,IR(62, 1),IR(1, 0),IR(149, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5939,IR(0, 0),IR(15566, 30)/* RuntimeAlignedAttributeALTERA */,IR(63, 1),IR(1, 0),IR(151, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5943,IR(0, 0),IR(15625, 14)/* IOPipesALTERA */,IR(64, 1),IR(1, 0),IR(153, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5945,IR(0, 0),IR(15652, 20)/* BlockingPipesALTERA */,IR(65, 1),IR(1, 0),IR(155, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {5948,IR(0, 0),IR(15691, 14)/* FPGARegALTERA */,IR(66, 1),IR(1, 0),IR(157, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6016,IR(0, 0),IR(15718, 19)/* DotProductInputAll */,IR(67, 1),IR(1, 0),IR(159, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6017,IR(0, 0),IR(15759, 22)/* DotProductInput4x8Bit */,IR(68, 1),IR(112, 1),IR(159, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6018,IR(0, 0),IR(15806, 28)/* DotProductInput4x8BitPacked */,IR(69, 1),IR(1, 0),IR(159, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6019,IR(0, 0),IR(15865, 11)/* DotProduct */,IR(70, 1),IR(1, 0),IR(159, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6020,IR(0, 0),IR(9500, 15)/* RayCullMaskKHR */,IR(0, 0),IR(1, 0),IR(32, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6022,IR(0, 0),IR(10779, 21)/* CooperativeMatrixKHR */,IR(0, 0),IR(1, 0),IR(160, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6024,IR(0, 0),IR(15890, 24)/* ReplicatedCompositesEXT */,IR(0, 0),IR(1, 0),IR(161, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6025,IR(0, 0),IR(15914, 16)/* BitInstructions */,IR(0, 0),IR(1, 0),IR(162, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6026,IR(0, 0),IR(15930, 25)/* GroupNonUniformRotateKHR */,IR(0, 0),IR(79, 1),IR(163, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6029,IR(0, 0),IR(15955, 15)/* FloatControls2 */,IR(0, 0),IR(1, 0),IR(164, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6030,IR(0, 0),IR(15970, 7)/* FMAKHR */,IR(0, 0),IR(1, 0),IR(165, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6032,IR(0, 0),IR(15977, 42)/* RayTracingOpacityMicromapExecutionModeKHR */,IR(0, 0),IR(3, 1),IR(166, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6033,IR(0, 0),IR(16019, 20)/* AtomicFloat32AddEXT */,IR(0, 0),IR(1, 0),IR(167, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6034,IR(0, 0),IR(16039, 20)/* AtomicFloat64AddEXT */,IR(0, 0),IR(1, 0),IR(167, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6089,IR(0, 0),IR(16059, 20)/* LongCompositesINTEL */,IR(0, 0),IR(1, 0),IR(168, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6094,IR(0, 0),IR(16079, 11)/* OptNoneEXT */,IR(71, 1),IR(1, 0),IR(169, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6095,IR(0, 0),IR(16103, 20)/* AtomicFloat16AddEXT */,IR(0, 0),IR(1, 0),IR(171, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6114,IR(0, 0),IR(16123, 21)/* DebugInfoModuleINTEL */,IR(0, 0),IR(1, 0),IR(172, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6115,IR(0, 0),IR(16144, 24)/* BFloat16ConversionINTEL */,IR(0, 0),IR(1, 0),IR(173, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6141,IR(0, 0),IR(16168, 16)/* SplitBarrierEXT */,IR(72, 1),IR(1, 0),IR(174, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6144,IR(0, 0),IR(16202, 19)/* ArithmeticFenceEXT */,IR(0, 0),IR(1, 0),IR(176, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6150,IR(0, 0),IR(16221, 30)/* FPGAClusterAttributesV2ALTERA */,IR(73, 1),IR(113, 1),IR(136, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6161,IR(0, 0),IR(16280, 28)/* FPGAKernelAttributesv2INTEL */,IR(0, 0),IR(114, 1),IR(133, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6162,IR(0, 0),IR(16308, 19)/* TaskSequenceALTERA */,IR(74, 1),IR(1, 0),IR(177, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6169,IR(0, 0),IR(16345, 16)/* FPMaxErrorINTEL */,IR(0, 0),IR(1, 0),IR(179, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6171,IR(0, 0),IR(16361, 25)/* FPGALatencyControlALTERA */,IR(75, 1),IR(1, 0),IR(180, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6174,IR(0, 0),IR(16410, 29)/* FPGAArgumentInterfacesALTERA */,IR(76, 1),IR(1, 0),IR(182, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6185,IR(0, 0),IR(9572, 19)/* DeviceBarrierINTEL */,IR(0, 0),IR(1, 0),IR(184, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6187,IR(0, 0),IR(16467, 30)/* GlobalVariableHostAccessINTEL */,IR(0, 0),IR(1, 0),IR(185, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6189,IR(0, 0),IR(16497, 36)/* GlobalVariableFPGADecorationsALTERA */,IR(77, 1),IR(1, 0),IR(186, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6207,IR(0, 0),IR(16568, 28)/* SubgroupBitcastShuffleINTEL */,IR(0, 0),IR(1, 0),IR(188, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6215,IR(0, 0),IR(16596, 26)/* FloatConversionsFToFINTEL */,IR(0, 0),IR(1, 0),IR(189, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6216,IR(0, 0),IR(16622, 26)/* FloatConversionsFToSINTEL */,IR(0, 0),IR(1, 0),IR(189, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6220,IR(0, 0),IR(16648, 28)/* SubgroupBufferPrefetchINTEL */,IR(0, 0),IR(1, 0),IR(190, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6226,IR(0, 0),IR(16676, 22)/* BFloat16ArithmeticEXT */,IR(0, 0),IR(92, 1),IR(191, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6228,IR(0, 0),IR(16698, 23)/* Subgroup2DBlockIOINTEL */,IR(0, 0),IR(1, 0),IR(192, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6229,IR(0, 0),IR(16721, 30)/* Subgroup2DBlockTransformINTEL */,IR(0, 0),IR(115, 1),IR(192, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6230,IR(0, 0),IR(16751, 30)/* Subgroup2DBlockTransposeINTEL */,IR(0, 0),IR(115, 1),IR(192, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6236,IR(0, 0),IR(16781, 38)/* SubgroupMatrixMultiplyAccumulateINTEL */,IR(0, 0),IR(1, 0),IR(193, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6241,IR(0, 0),IR(16819, 28)/* TernaryBitwiseFunctionINTEL */,IR(0, 0),IR(1, 0),IR(194, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6243,IR(0, 0),IR(16847, 32)/* UntypedVariableLengthArrayINTEL */,IR(0, 0),IR(116, 2),IR(122, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6245,IR(0, 0),IR(16879, 21)/* SpecConditionalINTEL */,IR(0, 0),IR(1, 0),IR(195, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6246,IR(0, 0),IR(16900, 22)/* FunctionVariantsINTEL */,IR(0, 0),IR(118, 1),IR(195, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6255,IR(0, 0),IR(16922, 23)/* AtomicBFloat16AddINTEL */,IR(0, 0),IR(92, 1),IR(196, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6256,IR(0, 0),IR(16945, 26)/* AtomicBFloat16MinMaxINTEL */,IR(0, 0),IR(92, 1),IR(196, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6257,IR(0, 0),IR(16971, 18)/* PredicatedIOINTEL */,IR(0, 0),IR(1, 0),IR(197, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6260,IR(0, 0),IR(16989, 32)/* AtomicInt16CompareExchangeINTEL */,IR(0, 0),IR(119, 1),IR(196, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6261,IR(0, 0),IR(17021, 18)/* Int16AtomicsINTEL */,IR(0, 0),IR(120, 1),IR(196, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6262,IR(0, 0),IR(17039, 29)/* AtomicBFloat16LoadStoreINTEL */,IR(0, 0),IR(92, 1),IR(196, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6265,IR(0, 0),IR(17068, 23)/* RoundedDivideSqrtINTEL */,IR(0, 0),IR(1, 0),IR(198, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6266,IR(0, 0),IR(17091, 11)/* PauseINTEL */,IR(0, 0),IR(1, 0),IR(199, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6400,IR(0, 0),IR(17102, 26)/* GroupUniformArithmeticKHR */,IR(0, 0),IR(1, 0),IR(200, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6425,IR(0, 0),IR(17128, 27)/* TensorFloat32RoundingINTEL */,IR(0, 0),IR(1, 0),IR(201, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6427,IR(0, 0),IR(17155, 25)/* MaskedGatherScatterINTEL */,IR(0, 0),IR(1, 0),IR(202, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6441,IR(0, 0),IR(17180, 19)/* CacheControlsINTEL */,IR(0, 0),IR(1, 0),IR(203, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6460,IR(0, 0),IR(17199, 20)/* RegisterLimitsINTEL */,IR(0, 0),IR(1, 0),IR(204, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6528,IR(0, 0),IR(17219, 20)/* BindlessImagesINTEL */,IR(0, 0),IR(1, 0),IR(205, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6912,IR(0, 0),IR(17239, 33)/* DotProductFloat16AccFloat32VALVE */,IR(0, 0),IR(121, 1),IR(206, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6913,IR(0, 0),IR(17272, 33)/* DotProductFloat16AccFloat16VALVE */,IR(0, 0),IR(121, 1),IR(206, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6914,IR(0, 0),IR(17305, 27)/* DotProductBFloat16AccVALVE */,IR(0, 0),IR(92, 1),IR(206, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {6915,IR(0, 0),IR(17332, 32)/* DotProductFloat8AccFloat32VALVE */,IR(0, 0),IR(122, 1),IR(206, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {7041,IR(0, 0),IR(17364, 17)/* IntrinsicSAMSUNG */,IR(0, 0),IR(1, 0),IR(207, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_CAPABILITY
  {0,IR(0, 0),IR(17381, 12)/* Unspecified */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {1,IR(0, 0),IR(17393, 8)/* Address */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {2,IR(0, 0),IR(17401, 8)/* Boolean */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {3,IR(0, 0),IR(17409, 6)/* Float */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {4,IR(0, 0),IR(17415, 7)/* Signed */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {5,IR(0, 0),IR(17422, 11)/* SignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {6,IR(0, 0),IR(17433, 9)/* Unsigned */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {7,IR(0, 0),IR(17442, 13)/* UnsignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {0,IR(0, 0),IR(17455, 6)/* Class */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {1,IR(0, 0),IR(17461, 10)/* Structure */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {2,IR(0, 0),IR(17471, 6)/* Union */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {0,IR(0, 0),IR(17477, 15)/* ImportedModule */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY
  {1,IR(0, 0),IR(17492, 20)/* ImportedDeclaration */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {1,IR(0, 0),IR(17517, 16)/* FlagIsProtected */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {2,IR(0, 0),IR(17533, 14)/* FlagIsPrivate */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {3,IR(0, 0),IR(17547, 13)/* FlagIsPublic */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {4,IR(0, 0),IR(17560, 12)/* FlagIsLocal */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {8,IR(0, 0),IR(17572, 17)/* FlagIsDefinition */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {16,IR(0, 0),IR(17589, 12)/* FlagFwdDecl */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {32,IR(0, 0),IR(17601, 15)/* FlagArtificial */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {64,IR(0, 0),IR(17616, 13)/* FlagExplicit */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {128,IR(0, 0),IR(17629, 15)/* FlagPrototyped */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {256,IR(0, 0),IR(17644, 18)/* FlagObjectPointer */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {512,IR(0, 0),IR(17662, 17)/* FlagStaticMember */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {1024,IR(0, 0),IR(17679, 21)/* FlagIndirectVariable */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {2048,IR(0, 0),IR(17700, 20)/* FlagLValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {4096,IR(0, 0),IR(17720, 20)/* FlagRValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {8192,IR(0, 0),IR(17740, 16)/* FlagIsOptimized */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {16384,IR(0, 0),IR(17756, 16)/* FlagIsEnumClass */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {32768,IR(0, 0),IR(17772, 20)/* FlagTypePassByValue */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {65536,IR(0, 0),IR(17792, 24)/* FlagTypePassByReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {0,IR(0, 0),IR(17816, 6)/* Deref */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {1,IR(0, 0),IR(17822, 5)/* Plus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {2,IR(0, 0),IR(17827, 6)/* Minus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {3,IR(0, 1),IR(17866, 11)/* PlusUconst */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {4,IR(1, 2),IR(17877, 9)/* BitPiece */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {5,IR(0, 0),IR(17886, 5)/* Swap */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {6,IR(0, 0),IR(17891, 7)/* Xderef */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {7,IR(0, 0),IR(17898, 11)/* StackValue */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {8,IR(0, 1),IR(17909, 7)/* Constu */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {9,IR(1, 2),IR(17916, 9)/* Fragment */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {0,IR(0, 0),IR(17925, 10)/* ConstType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {1,IR(0, 0),IR(17935, 13)/* VolatileType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {2,IR(0, 0),IR(17948, 13)/* RestrictType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {3,IR(0, 0),IR(17961, 11)/* AtomicType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {0,IR(0, 0),IR(17972, 10)/* Float16NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {1,IR(0, 0),IR(17982, 10)/* Float32NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {2,IR(0, 0),IR(17992, 10)/* Float64NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {3,IR(0, 0),IR(18002, 13)/* SignedInt8NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {4,IR(0, 0),IR(18015, 14)/* SignedInt16NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {5,IR(0, 0),IR(18029, 14)/* SignedInt32NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {6,IR(0, 0),IR(18043, 14)/* SignedInt64NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {7,IR(0, 0),IR(18057, 15)/* UnsignedInt8NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {8,IR(0, 0),IR(18072, 16)/* UnsignedInt16NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {9,IR(0, 0),IR(18088, 16)/* UnsignedInt32NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {10,IR(0, 0),IR(18104, 16)/* UnsignedInt64NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {1000491000,IR(0, 0),IR(18120, 19)/* SignedInt8PackedNV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {1000491001,IR(0, 0),IR(18139, 21)/* UnsignedInt8PackedNV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {1000491002,IR(0, 0),IR(18160, 12)/* FloatE4M3NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {1000491003,IR(0, 0),IR(18172, 12)/* FloatE5M2NV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COMPONENT_TYPE
  {0,IR(0, 0),IR(18184, 12)/* RowMajorKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {1,IR(0, 0),IR(18196, 15)/* ColumnMajorKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {4202,IR(0, 0),IR(18211, 25)/* RowBlockedInterleavedARM */,IR(0, 0),IR(123, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {4203,IR(0, 0),IR(18236, 28)/* ColumnBlockedInterleavedARM */,IR(0, 0),IR(123, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {0,IR(0, 0),IR(18264, 8)/* NoneKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {1,IR(0, 0),IR(18272, 27)/* MatrixASignedComponentsKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {2,IR(0, 0),IR(18299, 27)/* MatrixBSignedComponentsKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {4,IR(0, 0),IR(18326, 27)/* MatrixCSignedComponentsKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {8,IR(0, 0),IR(18353, 32)/* MatrixResultSignedComponentsKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {16,IR(0, 0),IR(18385, 26)/* SaturatingAccumulationKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {1,IR(0, 0),IR(18411, 4)/* Row */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {2,IR(0, 0),IR(18415, 7)/* Column */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {4,IR(0, 0),IR(18422, 4)/* 2x2 */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {0,IR(0, 0),IR(18426, 11)/* MatrixAKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {1,IR(0, 0),IR(18437, 11)/* MatrixBKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {2,IR(0, 0),IR(18448, 21)/* MatrixAccumulatorKHR */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {0,IR(0, 0),IR(18469, 11)/* RowMajorNV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {1,IR(0, 0),IR(18480, 14)/* ColumnMajorNV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {2,IR(0, 0),IR(18494, 21)/* InferencingOptimalNV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {3,IR(0, 0),IR(18515, 18)/* TrainingOptimalNV */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {0,IR(0, 0),IR(17381, 12)/* Unspecified */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {1,IR(0, 0),IR(17393, 8)/* Address */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {2,IR(0, 0),IR(17401, 8)/* Boolean */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {4,IR(0, 0),IR(17409, 6)/* Float */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {5,IR(0, 0),IR(17415, 7)/* Signed */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {6,IR(0, 0),IR(17422, 11)/* SignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {7,IR(0, 0),IR(17433, 9)/* Unsigned */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {8,IR(0, 0),IR(17442, 13)/* UnsignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {0,IR(0, 0),IR(17455, 6)/* Class */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {1,IR(0, 0),IR(17461, 10)/* Structure */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {2,IR(0, 0),IR(17471, 6)/* Union */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {1,IR(0, 0),IR(17517, 16)/* FlagIsProtected */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {2,IR(0, 0),IR(17533, 14)/* FlagIsPrivate */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {3,IR(0, 0),IR(17547, 13)/* FlagIsPublic */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {4,IR(0, 0),IR(17560, 12)/* FlagIsLocal */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {8,IR(0, 0),IR(17572, 17)/* FlagIsDefinition */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {16,IR(0, 0),IR(17589, 12)/* FlagFwdDecl */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {32,IR(0, 0),IR(17601, 15)/* FlagArtificial */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {64,IR(0, 0),IR(17616, 13)/* FlagExplicit */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {128,IR(0, 0),IR(17629, 15)/* FlagPrototyped */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {256,IR(0, 0),IR(17644, 18)/* FlagObjectPointer */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {512,IR(0, 0),IR(17662, 17)/* FlagStaticMember */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {1024,IR(0, 0),IR(17679, 21)/* FlagIndirectVariable */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {2048,IR(0, 0),IR(17700, 20)/* FlagLValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {4096,IR(0, 0),IR(17720, 20)/* FlagRValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {8192,IR(0, 0),IR(17740, 16)/* FlagIsOptimized */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {0,IR(0, 0),IR(17816, 6)/* Deref */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {1,IR(0, 0),IR(17822, 5)/* Plus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {2,IR(0, 0),IR(17827, 6)/* Minus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {3,IR(0, 1),IR(17866, 11)/* PlusUconst */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {4,IR(1, 2),IR(17877, 9)/* BitPiece */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {5,IR(0, 0),IR(17886, 5)/* Swap */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {6,IR(0, 0),IR(17891, 7)/* Xderef */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {7,IR(0, 0),IR(17898, 11)/* StackValue */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {8,IR(0, 1),IR(17909, 7)/* Constu */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_OPERATION
  {0,IR(0, 0),IR(17925, 10)/* ConstType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {1,IR(0, 0),IR(17935, 13)/* VolatileType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {2,IR(0, 0),IR(17948, 13)/* RestrictType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {0,IR(0, 0),IR(18533, 17)/* RelaxedPrecision */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {1,IR(0, 1),IR(18550, 7)/* SpecId */,IR(0, 0),IR(124, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {2,IR(0, 0),IR(18557, 6)/* Block */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {3,IR(0, 0),IR(18563, 12)/* BufferBlock */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),SPV_SPIRV_VERSION_WORD(1,3)}, // SPV_OPERAND_TYPE_DECORATION
  {4,IR(0, 0),IR(18575, 9)/* RowMajor */,IR(0, 0),IR(69, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5,IR(0, 0),IR(18584, 9)/* ColMajor */,IR(0, 0),IR(69, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6,IR(0, 1),IR(18593, 12)/* ArrayStride */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {7,IR(0, 1),IR(18605, 13)/* MatrixStride */,IR(0, 0),IR(69, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {8,IR(0, 0),IR(18618, 11)/* GLSLShared */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {9,IR(0, 0),IR(18629, 11)/* GLSLPacked */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {10,IR(0, 0),IR(18640, 8)/* CPacked */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {11,IR(3, 1),IR(18674, 8)/* BuiltIn */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {13,IR(0, 0),IR(18682, 14)/* NoPerspective */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {14,IR(0, 0),IR(18696, 5)/* Flat */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {15,IR(0, 0),IR(18701, 6)/* Patch */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {16,IR(0, 0),IR(18707, 9)/* Centroid */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {17,IR(0, 0),IR(18716, 7)/* Sample */,IR(0, 0),IR(25, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {18,IR(0, 0),IR(18723, 10)/* Invariant */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {19,IR(0, 0),IR(18733, 9)/* Restrict */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {20,IR(0, 0),IR(18742, 8)/* Aliased */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {21,IR(0, 0),IR(18750, 9)/* Volatile */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {22,IR(0, 0),IR(18759, 9)/* Constant */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {23,IR(0, 0),IR(18768, 9)/* Coherent */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {24,IR(0, 0),IR(18777, 12)/* NonWritable */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {25,IR(0, 0),IR(18789, 12)/* NonReadable */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {26,IR(0, 0),IR(18801, 8)/* Uniform */,IR(0, 0),IR(126, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {27,IR(4, 1),IR(18835, 10)/* UniformId */,IR(0, 0),IR(126, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {28,IR(0, 0),IR(18845, 20)/* SaturatedConversion */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {29,IR(0, 1),IR(18865, 7)/* Stream */,IR(0, 0),IR(128, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {30,IR(0, 1),IR(18872, 9)/* Location */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {31,IR(0, 1),IR(18881, 10)/* Component */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {32,IR(0, 1),IR(18891, 6)/* Index */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {33,IR(0, 1),IR(18897, 8)/* Binding */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {34,IR(0, 1),IR(18905, 14)/* DescriptorSet */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {35,IR(0, 1),IR(18919, 7)/* Offset */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {36,IR(0, 1),IR(18926, 10)/* XfbBuffer */,IR(0, 0),IR(129, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {37,IR(0, 1),IR(18936, 10)/* XfbStride */,IR(0, 0),IR(129, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {38,IR(5, 1),IR(18992, 14)/* FuncParamAttr */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {39,IR(6, 1),IR(19040, 15)/* FPRoundingMode */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {40,IR(7, 1),IR(19090, 15)/* FPFastMathMode */,IR(0, 0),IR(130, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {41,IR(8, 2),IR(19167, 18)/* LinkageAttributes */,IR(0, 0),IR(96, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {42,IR(0, 0),IR(19185, 14)/* NoContraction */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {43,IR(0, 1),IR(19199, 21)/* InputAttachmentIndex */,IR(0, 0),IR(101, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {44,IR(0, 1),IR(19220, 10)/* Alignment */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {45,IR(0, 1),IR(19230, 14)/* MaxByteOffset */,IR(0, 0),IR(1, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {46,IR(10, 1),IR(19264, 12)/* AlignmentId */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,2),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {47,IR(10, 1),IR(19276, 16)/* MaxByteOffsetId */,IR(0, 0),IR(1, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,2),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4216,IR(0, 0),IR(19292, 44)/* SaturatedToLargestFloat8NormalConversionEXT */,IR(0, 0),IR(122, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4469,IR(0, 0),IR(19336, 13)/* NoSignedWrap */,IR(0, 0),IR(1, 0),IR(208, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4470,IR(0, 0),IR(19349, 15)/* NoUnsignedWrap */,IR(0, 0),IR(1, 0),IR(208, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4487,IR(0, 0),IR(19364, 18)/* WeightTextureQCOM */,IR(0, 0),IR(1, 0),IR(53, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4488,IR(0, 0),IR(19382, 22)/* BlockMatchTextureQCOM */,IR(0, 0),IR(1, 0),IR(53, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4499,IR(0, 0),IR(19404, 22)/* BlockMatchSamplerQCOM */,IR(0, 0),IR(1, 0),IR(56, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {4999,IR(0, 0),IR(19426, 18)/* ExplicitInterpAMD */,IR(0, 0),IR(1, 0),IR(10, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5019,IR(10, 1),IR(19444, 32)/* NodeSharesPayloadLimitsWithAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5020,IR(10, 1),IR(19476, 20)/* NodeMaxPayloadsAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5078,IR(0, 0),IR(19496, 23)/* TrackFinishWritingAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5091,IR(10, 1),IR(19519, 20)/* PayloadNodeNameAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5098,IR(10, 1),IR(19539, 25)/* PayloadNodeBaseIndexAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5099,IR(0, 0),IR(19564, 27)/* PayloadNodeSparseArrayAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5100,IR(10, 1),IR(19591, 25)/* PayloadNodeArraySizeAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5105,IR(0, 0),IR(19616, 28)/* PayloadDispatchIndirectAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5124,IR(10, 1),IR(19644, 17)/* ArrayStrideIdEXT */,IR(0, 0),IR(44, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5125,IR(10, 1),IR(19661, 12)/* OffsetIdEXT */,IR(0, 0),IR(44, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5145,IR(0, 0),IR(19673, 14)/* UTFEncodedKHR */,IR(0, 0),IR(132, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5248,IR(0, 0),IR(19687, 19)/* OverrideCoverageNV */,IR(0, 0),IR(133, 1),IR(77, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5250,IR(0, 0),IR(19706, 14)/* PassthroughNV */,IR(0, 0),IR(134, 1),IR(78, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5252,IR(0, 0),IR(19720, 19)/* ViewportRelativeNV */,IR(0, 0),IR(100, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5256,IR(0, 1),IR(19739, 28)/* SecondaryViewportRelativeNV */,IR(0, 0),IR(48, 1),IR(14, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5271,IR(0, 0),IR(19767, 16)/* PerPrimitiveEXT */,IR(78, 1),IR(135, 2),IR(209, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5272,IR(0, 0),IR(19798, 10)/* PerViewNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5273,IR(0, 0),IR(19808, 10)/* PerTaskNV */,IR(0, 0),IR(52, 1),IR(18, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5285,IR(0, 0),IR(19818, 13)/* PerVertexKHR */,IR(79, 1),IR(53, 1),IR(19, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5300,IR(0, 0),IR(19843, 11)/* NonUniform */,IR(80, 1),IR(103, 1),IR(88, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5355,IR(0, 0),IR(19868, 16)/* RestrictPointer */,IR(81, 1),IR(2, 1),IR(0, 2),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5356,IR(0, 0),IR(19903, 15)/* AliasedPointer */,IR(82, 1),IR(2, 1),IR(0, 2),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5358,IR(0, 1),IR(19936, 15)/* MemberOffsetNV */,IR(0, 0),IR(137, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5386,IR(0, 0),IR(19951, 30)/* HitObjectShaderRecordBufferNV */,IR(0, 0),IR(138, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5389,IR(0, 0),IR(19981, 31)/* HitObjectShaderRecordBufferEXT */,IR(0, 0),IR(139, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5397,IR(0, 1),IR(20012, 7)/* BankNV */,IR(0, 0),IR(137, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5398,IR(0, 0),IR(20019, 18)/* BindlessSamplerNV */,IR(0, 0),IR(140, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5399,IR(0, 0),IR(20037, 16)/* BindlessImageNV */,IR(0, 0),IR(140, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5400,IR(0, 0),IR(20053, 15)/* BoundSamplerNV */,IR(0, 0),IR(140, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5401,IR(0, 0),IR(20068, 13)/* BoundImageNV */,IR(0, 0),IR(140, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5440,IR(0, 0),IR(20081, 30)/* CooperativeMatrixTransposeEXT */,IR(0, 0),IR(141, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5599,IR(0, 1),IR(20111, 14)/* SIMTCallINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5602,IR(0, 0),IR(20125, 26)/* ReferencedIndirectlyINTEL */,IR(0, 0),IR(143, 1),IR(116, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5607,IR(11, 1),IR(20151, 13)/* ClobberINTEL */,IR(0, 0),IR(144, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5608,IR(0, 0),IR(20164, 17)/* SideEffectsINTEL */,IR(0, 0),IR(144, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5624,IR(0, 0),IR(20181, 27)/* VectorComputeVariableINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5625,IR(0, 1),IR(20208, 21)/* FuncParamIOKindINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5626,IR(0, 0),IR(20229, 27)/* VectorComputeFunctionINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5627,IR(0, 0),IR(20256, 15)/* StackCallINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5628,IR(0, 1),IR(20271, 26)/* GlobalVariableOffsetINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5634,IR(10, 1),IR(20297, 14)/* CounterBuffer */,IR(83, 1),IR(1, 0),IR(211, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5635,IR(11, 1),IR(20335, 13)/* UserSemantic */,IR(84, 1),IR(1, 0),IR(211, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5636,IR(11, 1),IR(20367, 15)/* UserTypeGOOGLE */,IR(0, 0),IR(1, 0),IR(212, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5822,IR(12, 2),IR(20382, 26)/* FunctionRoundingModeINTEL */,IR(0, 0),IR(145, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5823,IR(14, 2),IR(20439, 24)/* FunctionDenormModeINTEL */,IR(0, 0),IR(145, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5825,IR(0, 0),IR(20463, 15)/* RegisterALTERA */,IR(85, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5826,IR(11, 1),IR(20492, 13)/* MemoryALTERA */,IR(86, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5827,IR(0, 1),IR(20517, 15)/* NumbanksALTERA */,IR(87, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5828,IR(0, 1),IR(20546, 16)/* BankwidthALTERA */,IR(88, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5829,IR(0, 1),IR(20577, 23)/* MaxPrivateCopiesALTERA */,IR(89, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5830,IR(0, 0),IR(20622, 17)/* SinglepumpALTERA */,IR(90, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5831,IR(0, 0),IR(20655, 17)/* DoublepumpALTERA */,IR(91, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5832,IR(0, 1),IR(20688, 20)/* MaxReplicatesALTERA */,IR(92, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5833,IR(0, 0),IR(20727, 21)/* SimpleDualPortALTERA */,IR(93, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5834,IR(16, 2),IR(20768, 12)/* MergeALTERA */,IR(94, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5835,IR(18, 1),IR(20833, 15)/* BankBitsALTERA */,IR(95, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5836,IR(0, 1),IR(20862, 21)/* ForcePow2DepthALTERA */,IR(96, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5883,IR(0, 1),IR(20903, 17)/* StridesizeALTERA */,IR(97, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5884,IR(0, 1),IR(20936, 15)/* WordsizeALTERA */,IR(98, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5885,IR(0, 0),IR(20965, 19)/* TrueDualPortALTERA */,IR(99, 1),IR(146, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5899,IR(0, 0),IR(21002, 20)/* BurstCoalesceALTERA */,IR(100, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5900,IR(0, 1),IR(21041, 16)/* CacheSizeALTERA */,IR(101, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5901,IR(0, 0),IR(21072, 29)/* DontStaticallyCoalesceALTERA */,IR(102, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5902,IR(0, 1),IR(21129, 15)/* PrefetchALTERA */,IR(103, 1),IR(147, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5905,IR(0, 0),IR(21158, 18)/* StallEnableALTERA */,IR(104, 1),IR(113, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5907,IR(0, 0),IR(21193, 26)/* FuseLoopsInFunctionALTERA */,IR(105, 1),IR(148, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5909,IR(1, 2),IR(21244, 20)/* MathOpDSPModeALTERA */,IR(106, 1),IR(149, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5914,IR(10, 1),IR(21283, 16)/* AliasScopeINTEL */,IR(0, 0),IR(150, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5915,IR(10, 1),IR(21299, 13)/* NoAliasINTEL */,IR(0, 0),IR(150, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5917,IR(0, 1),IR(21312, 25)/* InitiationIntervalALTERA */,IR(107, 1),IR(151, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5918,IR(0, 1),IR(21361, 21)/* MaxConcurrencyALTERA */,IR(108, 1),IR(151, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5919,IR(0, 1),IR(21402, 21)/* PipelineEnableALTERA */,IR(109, 1),IR(151, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5921,IR(0, 1),IR(21443, 21)/* BufferLocationALTERA */,IR(110, 1),IR(152, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {5944,IR(0, 1),IR(21484, 20)/* IOPipeStorageALTERA */,IR(111, 1),IR(153, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6080,IR(19, 2),IR(21557, 31)/* FunctionFloatingPointModeINTEL */,IR(0, 0),IR(145, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6085,IR(0, 0),IR(21588, 25)/* SingleElementVectorINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6087,IR(0, 0),IR(21613, 35)/* VectorComputeCallableFunctionINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6140,IR(0, 0),IR(21648, 18)/* MediaBlockIOINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6151,IR(0, 0),IR(21666, 16)/* StallFreeALTERA */,IR(112, 1),IR(154, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6170,IR(21, 1),IR(21728, 26)/* FPMaxErrorDecorationINTEL */,IR(0, 0),IR(155, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6172,IR(0, 1),IR(21754, 26)/* LatencyControlLabelALTERA */,IR(113, 1),IR(156, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6173,IR(22, 3),IR(21805, 31)/* LatencyControlConstraintALTERA */,IR(114, 1),IR(156, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6175,IR(0, 0),IR(21866, 28)/* ConduitKernelArgumentALTERA */,IR(115, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6176,IR(0, 0),IR(21921, 32)/* RegisterMapKernelArgumentALTERA */,IR(116, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6177,IR(0, 1),IR(21984, 34)/* MMHostInterfaceAddressWidthALTERA */,IR(117, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6178,IR(0, 1),IR(22051, 31)/* MMHostInterfaceDataWidthALTERA */,IR(118, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6179,IR(0, 1),IR(22112, 29)/* MMHostInterfaceLatencyALTERA */,IR(119, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6180,IR(25, 1),IR(22203, 35)/* MMHostInterfaceReadWriteModeALTERA */,IR(120, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6181,IR(0, 1),IR(22272, 30)/* MMHostInterfaceMaxBurstALTERA */,IR(121, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6182,IR(0, 1),IR(22331, 33)/* MMHostInterfaceWaitRequestALTERA */,IR(122, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6183,IR(0, 0),IR(22396, 27)/* StableKernelArgumentALTERA */,IR(123, 1),IR(157, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6188,IR(26, 2),IR(22488, 16)/* HostAccessINTEL */,IR(0, 0),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6190,IR(28, 1),IR(22551, 15)/* InitModeALTERA */,IR(124, 1),IR(159, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6191,IR(0, 1),IR(22580, 29)/* ImplementInRegisterMapALTERA */,IR(125, 1),IR(159, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6247,IR(10, 1),IR(22637, 17)/* ConditionalINTEL */,IR(0, 0),IR(118, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6442,IR(29, 2),IR(22690, 22)/* CacheControlLoadINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {6443,IR(31, 2),IR(22749, 23)/* CacheControlStoreINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {7040,IR(0, 1),IR(17364, 17)/* IntrinsicSAMSUNG */,IR(0, 0),IR(161, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DECORATION
  {0,IR(0, 0),IR(22772, 3)/* 1D */,IR(0, 0),IR(75, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {1,IR(0, 0),IR(22775, 3)/* 2D */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {2,IR(0, 0),IR(22778, 3)/* 3D */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {3,IR(0, 0),IR(22781, 5)/* Cube */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {4,IR(0, 0),IR(22786, 5)/* Rect */,IR(0, 0),IR(74, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {5,IR(0, 0),IR(22791, 7)/* Buffer */,IR(0, 0),IR(76, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {6,IR(0, 0),IR(22798, 12)/* SubpassData */,IR(0, 0),IR(101, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {4173,IR(0, 0),IR(22810, 17)/* TileImageDataEXT */,IR(0, 0),IR(162, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_DIMENSIONALITY
  {0,IR(0, 1),IR(22827, 12)/* Invocations */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {1,IR(0, 0),IR(22839, 13)/* SpacingEqual */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {2,IR(0, 0),IR(22852, 22)/* SpacingFractionalEven */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {3,IR(0, 0),IR(22874, 21)/* SpacingFractionalOdd */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4,IR(0, 0),IR(22895, 14)/* VertexOrderCw */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5,IR(0, 0),IR(22909, 15)/* VertexOrderCcw */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6,IR(0, 0),IR(22924, 19)/* PixelCenterInteger */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {7,IR(0, 0),IR(22943, 16)/* OriginUpperLeft */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {8,IR(0, 0),IR(22959, 16)/* OriginLowerLeft */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {9,IR(0, 0),IR(22975, 19)/* EarlyFragmentTests */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {10,IR(0, 0),IR(22994, 10)/* PointMode */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {11,IR(0, 0),IR(23004, 4)/* Xfb */,IR(0, 0),IR(129, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {12,IR(0, 0),IR(23008, 15)/* DepthReplacing */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {14,IR(0, 0),IR(23023, 13)/* DepthGreater */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {15,IR(0, 0),IR(23036, 10)/* DepthLess */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {16,IR(0, 0),IR(23046, 15)/* DepthUnchanged */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {17,IR(22, 3),IR(23061, 10)/* LocalSize */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {18,IR(22, 3),IR(23071, 14)/* LocalSizeHint */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {19,IR(0, 0),IR(23085, 12)/* InputPoints */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {20,IR(0, 0),IR(23097, 11)/* InputLines */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {21,IR(0, 0),IR(23108, 20)/* InputLinesAdjacency */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {22,IR(0, 0),IR(23128, 10)/* Triangles */,IR(0, 0),IR(12, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {23,IR(0, 0),IR(23138, 24)/* InputTrianglesAdjacency */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {24,IR(0, 0),IR(23162, 6)/* Quads */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {25,IR(0, 0),IR(23168, 9)/* Isolines */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {26,IR(0, 1),IR(23177, 15)/* OutputVertices */,IR(0, 0),IR(163, 4),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {27,IR(0, 0),IR(23192, 13)/* OutputPoints */,IR(0, 0),IR(167, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {28,IR(0, 0),IR(23205, 16)/* OutputLineStrip */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {29,IR(0, 0),IR(23221, 20)/* OutputTriangleStrip */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {30,IR(0, 1),IR(23241, 12)/* VecTypeHint */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {31,IR(0, 0),IR(23253, 15)/* ContractionOff */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {33,IR(0, 0),IR(23268, 12)/* Initializer */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {34,IR(0, 0),IR(23280, 10)/* Finalizer */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {35,IR(0, 1),IR(6864, 13)/* SubgroupSize */,IR(0, 0),IR(170, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {36,IR(0, 1),IR(23290, 22)/* SubgroupsPerWorkgroup */,IR(0, 0),IR(170, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {37,IR(10, 1),IR(23312, 24)/* SubgroupsPerWorkgroupId */,IR(0, 0),IR(170, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,2),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {38,IR(33, 3),IR(23336, 12)/* LocalSizeId */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,2),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {39,IR(33, 3),IR(23348, 16)/* LocalSizeHintId */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,2),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4169,IR(0, 0),IR(23364, 34)/* NonCoherentColorAttachmentReadEXT */,IR(0, 0),IR(162, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4170,IR(0, 0),IR(23398, 34)/* NonCoherentDepthAttachmentReadEXT */,IR(0, 0),IR(171, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4171,IR(0, 0),IR(23432, 36)/* NonCoherentStencilAttachmentReadEXT */,IR(0, 0),IR(172, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4421,IR(0, 0),IR(23468, 30)/* SubgroupUniformControlFlowKHR */,IR(0, 0),IR(3, 1),IR(213, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4446,IR(0, 0),IR(23498, 18)/* PostDepthCoverage */,IR(0, 0),IR(173, 1),IR(46, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4459,IR(0, 1),IR(11325, 15)/* DenormPreserve */,IR(0, 0),IR(174, 1),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4460,IR(0, 1),IR(11340, 18)/* DenormFlushToZero */,IR(0, 0),IR(175, 1),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4461,IR(0, 1),IR(11358, 25)/* SignedZeroInfNanPreserve */,IR(0, 0),IR(176, 1),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4462,IR(0, 1),IR(11383, 16)/* RoundingModeRTE */,IR(0, 0),IR(177, 1),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4463,IR(0, 1),IR(11399, 16)/* RoundingModeRTZ */,IR(0, 0),IR(178, 1),IR(48, 1),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4489,IR(0, 0),IR(23516, 34)/* NonCoherentTileAttachmentReadQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4490,IR(22, 3),IR(23550, 20)/* TileShadingRateQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4507,IR(0, 0),IR(23570, 21)/* SubgroupSizeHalfQCOM */,IR(0, 0),IR(179, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {4508,IR(0, 0),IR(23591, 21)/* SubgroupSizeFullQCOM */,IR(0, 0),IR(179, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5017,IR(0, 0),IR(23612, 29)/* EarlyAndLateFragmentTestsAMD */,IR(0, 0),IR(3, 1),IR(214, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5027,IR(0, 0),IR(23641, 23)/* StencilRefReplacingEXT */,IR(0, 0),IR(42, 1),IR(11, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5069,IR(0, 0),IR(23664, 15)/* CoalescingAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5070,IR(10, 1),IR(23679, 15)/* IsApiEntryAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5071,IR(10, 1),IR(23694, 21)/* MaxNodeRecursionAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5072,IR(33, 3),IR(23715, 24)/* StaticNumWorkgroupsAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5073,IR(10, 1),IR(7757, 16)/* ShaderIndexAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5077,IR(33, 3),IR(23739, 21)/* MaxNumWorkgroupsAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5079,IR(0, 0),IR(23760, 28)/* StencilRefUnchangedFrontAMD */,IR(0, 0),IR(42, 1),IR(215, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5080,IR(0, 0),IR(23788, 26)/* StencilRefGreaterFrontAMD */,IR(0, 0),IR(42, 1),IR(215, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5081,IR(0, 0),IR(23814, 23)/* StencilRefLessFrontAMD */,IR(0, 0),IR(42, 1),IR(215, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5082,IR(0, 0),IR(23837, 27)/* StencilRefUnchangedBackAMD */,IR(0, 0),IR(42, 1),IR(215, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5083,IR(0, 0),IR(23864, 25)/* StencilRefGreaterBackAMD */,IR(0, 0),IR(42, 1),IR(215, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5084,IR(0, 0),IR(23889, 22)/* StencilRefLessBackAMD */,IR(0, 0),IR(42, 1),IR(215, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5088,IR(0, 0),IR(23911, 19)/* QuadDerivativesKHR */,IR(0, 0),IR(180, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5089,IR(0, 0),IR(23930, 20)/* RequireFullQuadsKHR */,IR(0, 0),IR(180, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5102,IR(36, 2),IR(23950, 20)/* SharesInputWithAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5157,IR(0, 0),IR(23970, 20)/* ArithmeticPoisonKHR */,IR(0, 0),IR(181, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5269,IR(0, 0),IR(23990, 15)/* OutputLinesEXT */,IR(126, 1),IR(135, 2),IR(209, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5270,IR(0, 1),IR(24019, 20)/* OutputPrimitivesEXT */,IR(127, 1),IR(135, 2),IR(209, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5289,IR(0, 0),IR(24058, 24)/* DerivativeGroupQuadsKHR */,IR(128, 1),IR(182, 1),IR(84, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5290,IR(0, 0),IR(24105, 25)/* DerivativeGroupLinearKHR */,IR(129, 1),IR(183, 1),IR(84, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5298,IR(0, 0),IR(24154, 19)/* OutputTrianglesEXT */,IR(130, 1),IR(135, 2),IR(209, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5366,IR(0, 0),IR(24191, 25)/* PixelInterlockOrderedEXT */,IR(0, 0),IR(184, 1),IR(92, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5367,IR(0, 0),IR(24216, 27)/* PixelInterlockUnorderedEXT */,IR(0, 0),IR(184, 1),IR(92, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5368,IR(0, 0),IR(24243, 26)/* SampleInterlockOrderedEXT */,IR(0, 0),IR(185, 1),IR(92, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5369,IR(0, 0),IR(24269, 28)/* SampleInterlockUnorderedEXT */,IR(0, 0),IR(185, 1),IR(92, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5370,IR(0, 0),IR(24297, 31)/* ShadingRateInterlockOrderedEXT */,IR(0, 0),IR(186, 1),IR(92, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5371,IR(0, 0),IR(24328, 33)/* ShadingRateInterlockUnorderedEXT */,IR(0, 0),IR(186, 1),IR(92, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5427,IR(0, 0),IR(13870, 23)/* Shader64BitIndexingEXT */,IR(0, 0),IR(187, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5618,IR(0, 1),IR(24361, 27)/* SharedLocalMemorySizeINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5620,IR(0, 1),IR(24388, 21)/* RoundingModeRTPINTEL */,IR(0, 0),IR(188, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5621,IR(0, 1),IR(24409, 21)/* RoundingModeRTNINTEL */,IR(0, 0),IR(188, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5622,IR(0, 1),IR(24430, 26)/* FloatingPointModeALTINTEL */,IR(0, 0),IR(188, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5623,IR(0, 1),IR(24456, 27)/* FloatingPointModeIEEEINTEL */,IR(0, 0),IR(188, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5893,IR(22, 3),IR(24483, 22)/* MaxWorkgroupSizeINTEL */,IR(0, 0),IR(189, 1),IR(133, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5894,IR(0, 1),IR(24505, 16)/* MaxWorkDimINTEL */,IR(0, 0),IR(189, 1),IR(133, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5895,IR(0, 0),IR(24521, 20)/* NoGlobalOffsetINTEL */,IR(0, 0),IR(189, 1),IR(133, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5896,IR(0, 1),IR(24541, 22)/* NumSIMDWorkitemsINTEL */,IR(0, 0),IR(114, 1),IR(133, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {5903,IR(0, 1),IR(24563, 28)/* SchedulerTargetFmaxMhzINTEL */,IR(0, 0),IR(114, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6023,IR(0, 0),IR(24591, 24)/* MaximallyReconvergesKHR */,IR(0, 0),IR(3, 1),IR(217, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6028,IR(36, 2),IR(24615, 18)/* FPFastMathDefault */,IR(0, 0),IR(190, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6031,IR(10, 1),IR(24633, 21)/* OpacityMicromapIdKHR */,IR(0, 0),IR(191, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6154,IR(0, 1),IR(24654, 24)/* StreamingInterfaceINTEL */,IR(0, 0),IR(114, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6160,IR(0, 1),IR(24678, 26)/* RegisterMapInterfaceINTEL */,IR(0, 0),IR(192, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6417,IR(0, 1),IR(24704, 23)/* NamedBarrierCountINTEL */,IR(0, 0),IR(142, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6461,IR(0, 1),IR(24727, 22)/* MaximumRegistersINTEL */,IR(0, 0),IR(193, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6462,IR(10, 1),IR(24749, 24)/* MaximumRegistersIdINTEL */,IR(0, 0),IR(193, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {6463,IR(38, 1),IR(24824, 27)/* NamedMaximumRegistersINTEL */,IR(0, 0),IR(193, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODE
  {0,IR(0, 0),IR(24851, 7)/* Vertex */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {1,IR(0, 0),IR(24858, 20)/* TessellationControl */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {2,IR(0, 0),IR(24878, 23)/* TessellationEvaluation */,IR(0, 0),IR(24, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {3,IR(0, 0),IR(6345, 9)/* Geometry */,IR(0, 0),IR(72, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {4,IR(0, 0),IR(17916, 9)/* Fragment */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5,IR(0, 0),IR(24901, 10)/* GLCompute */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {6,IR(0, 0),IR(6112, 7)/* Kernel */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5267,IR(0, 0),IR(24911, 7)/* TaskNV */,IR(0, 0),IR(52, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5268,IR(0, 0),IR(24918, 7)/* MeshNV */,IR(0, 0),IR(52, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5313,IR(0, 0),IR(24925, 17)/* RayGenerationKHR */,IR(131, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5314,IR(0, 0),IR(24958, 16)/* IntersectionKHR */,IR(132, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5315,IR(0, 0),IR(24989, 10)/* AnyHitKHR */,IR(133, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5316,IR(0, 0),IR(25008, 14)/* ClosestHitKHR */,IR(134, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5317,IR(0, 0),IR(25035, 8)/* MissKHR */,IR(135, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5318,IR(0, 0),IR(25050, 12)/* CallableKHR */,IR(136, 1),IR(56, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5364,IR(0, 0),IR(25073, 8)/* TaskEXT */,IR(0, 0),IR(55, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {5365,IR(0, 0),IR(25081, 8)/* MeshEXT */,IR(0, 0),IR(55, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_EXECUTION_MODEL
  {0,IR(0, 0),IR(25089, 9)/* Preserve */,IR(0, 0),IR(145, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPDENORM_MODE
  {1,IR(0, 0),IR(25098, 12)/* FlushToZero */,IR(0, 0),IR(145, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPDENORM_MODE
  {0,IR(0, 0),IR(25110, 12)/* BFloat16KHR */,IR(0, 0),IR(92, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4214,IR(0, 0),IR(25122, 14)/* Float8E4M3EXT */,IR(0, 0),IR(122, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4215,IR(0, 0),IR(25136, 14)/* Float8E5M2EXT */,IR(0, 0),IR(122, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4223,IR(0, 0),IR(25150, 14)/* Float6E2M3EXT */,IR(0, 0),IR(194, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4224,IR(0, 0),IR(25164, 14)/* Float6E3M2EXT */,IR(0, 0),IR(194, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4225,IR(0, 0),IR(25178, 14)/* Float4E2M1EXT */,IR(0, 0),IR(195, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4226,IR(0, 0),IR(10820, 22)/* Float8UnsignedE8M0EXT */,IR(0, 0),IR(196, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {4227,IR(0, 0),IR(10842, 10)/* MXInt8EXT */,IR(0, 0),IR(197, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPENCODING
  {0,IR(0, 0),IR(25192, 5)/* IEEE */,IR(0, 0),IR(145, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPOPERATION_MODE
  {1,IR(0, 0),IR(25197, 4)/* ALT */,IR(0, 0),IR(145, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FPOPERATION_MODE
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {1,IR(0, 0),IR(25201, 7)/* NotNaN */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {2,IR(0, 0),IR(25208, 7)/* NotInf */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {4,IR(0, 0),IR(25215, 4)/* NSZ */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {8,IR(0, 0),IR(25219, 11)/* AllowRecip */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {16,IR(0, 0),IR(25230, 5)/* Fast */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {65536,IR(0, 0),IR(25235, 14)/* AllowContract */,IR(137, 1),IR(198, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {131072,IR(0, 0),IR(25272, 13)/* AllowReassoc */,IR(138, 1),IR(198, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {262144,IR(0, 0),IR(25303, 15)/* AllowTransform */,IR(0, 0),IR(190, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {0,IR(0, 0),IR(25318, 4)/* RTE */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {1,IR(0, 0),IR(25322, 4)/* RTZ */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {2,IR(0, 0),IR(25326, 4)/* RTP */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {3,IR(0, 0),IR(25330, 4)/* RTN */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {1,IR(0, 0),IR(25334, 16)/* Vertical2Pixels */,IR(0, 0),IR(38, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {2,IR(0, 0),IR(25350, 16)/* Vertical4Pixels */,IR(0, 0),IR(38, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {4,IR(0, 0),IR(25366, 18)/* Horizontal2Pixels */,IR(0, 0),IR(38, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {8,IR(0, 0),IR(25384, 18)/* Horizontal4Pixels */,IR(0, 0),IR(38, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {1,IR(0, 0),IR(25402, 7)/* Inline */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {2,IR(0, 0),IR(25409, 11)/* DontInline */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {4,IR(0, 0),IR(25420, 5)/* Pure */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {8,IR(0, 0),IR(25425, 6)/* Const */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {65536,IR(0, 0),IR(16079, 11)/* OptNoneEXT */,IR(71, 1),IR(200, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {0,IR(0, 0),IR(25431, 5)/* Zext */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {1,IR(0, 0),IR(25436, 5)/* Sext */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {2,IR(0, 0),IR(25441, 6)/* ByVal */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {3,IR(0, 0),IR(25447, 5)/* Sret */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {4,IR(0, 0),IR(25452, 8)/* NoAlias */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {5,IR(0, 0),IR(25460, 10)/* NoCapture */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {6,IR(0, 0),IR(25470, 8)/* NoWrite */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {7,IR(0, 0),IR(25478, 12)/* NoReadWrite */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {5940,IR(0, 0),IR(25490, 21)/* RuntimeAlignedALTERA */,IR(139, 1),IR(201, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {0,IR(0, 0),IR(25531, 14)/* Gather4x1QCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GATHER_MODES
  {1,IR(0, 0),IR(25545, 12)/* GatherDQCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GATHER_MODES
  {2,IR(0, 0),IR(25557, 13)/* GatherH2QCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GATHER_MODES
  {3,IR(0, 0),IR(25570, 13)/* GatherV2QCOM */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GATHER_MODES
  {0,IR(0, 0),IR(25583, 7)/* Reduce */,IR(0, 0),IR(202, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {1,IR(0, 0),IR(25590, 14)/* InclusiveScan */,IR(0, 0),IR(202, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {2,IR(0, 0),IR(25604, 14)/* ExclusiveScan */,IR(0, 0),IR(202, 3),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {3,IR(0, 0),IR(25618, 16)/* ClusteredReduce */,IR(0, 0),IR(205, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {6,IR(0, 0),IR(25634, 21)/* PartitionedReduceEXT */,IR(140, 1),IR(206, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {7,IR(0, 0),IR(25675, 28)/* PartitionedInclusiveScanEXT */,IR(141, 1),IR(206, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {8,IR(0, 0),IR(25730, 28)/* PartitionedExclusiveScanEXT */,IR(142, 1),IR(206, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_GROUP_OPERATION
  {0,IR(0, 0),IR(25785, 10)/* NoneINTEL */,IR(0, 0),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {1,IR(0, 0),IR(25795, 10)/* ReadINTEL */,IR(0, 0),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {2,IR(0, 0),IR(25805, 11)/* WriteINTEL */,IR(0, 0),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {3,IR(0, 0),IR(25816, 15)/* ReadWriteINTEL */,IR(0, 0),IR(158, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {1,IR(10, 1),IR(25831, 5)/* Bias */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {2,IR(10, 1),IR(25836, 4)/* Lod */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {4,IR(36, 2),IR(25840, 5)/* Grad */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {8,IR(10, 1),IR(25845, 12)/* ConstOffset */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {16,IR(10, 1),IR(18919, 7)/* Offset */,IR(0, 0),IR(207, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {32,IR(10, 1),IR(25857, 13)/* ConstOffsets */,IR(0, 0),IR(207, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {64,IR(10, 1),IR(18716, 7)/* Sample */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {128,IR(10, 1),IR(10088, 7)/* MinLod */,IR(0, 0),IR(208, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {256,IR(4, 1),IR(25870, 19)/* MakeTexelAvailable */,IR(143, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {512,IR(4, 1),IR(25911, 17)/* MakeTexelVisible */,IR(144, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {1024,IR(0, 0),IR(25948, 16)/* NonPrivateTexel */,IR(145, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {2048,IR(0, 0),IR(25983, 14)/* VolatileTexel */,IR(146, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {4096,IR(0, 0),IR(26014, 11)/* SignExtend */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {8192,IR(0, 0),IR(26025, 11)/* ZeroExtend */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {16384,IR(0, 0),IR(26036, 12)/* Nontemporal */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {65536,IR(10, 1),IR(26048, 8)/* Offsets */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE
  {0,IR(0, 0),IR(26056, 10)/* SnormInt8 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {1,IR(0, 0),IR(26066, 11)/* SnormInt16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {2,IR(0, 0),IR(26077, 10)/* UnormInt8 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {3,IR(0, 0),IR(26087, 11)/* UnormInt16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {4,IR(0, 0),IR(26098, 14)/* UnormShort565 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {5,IR(0, 0),IR(26112, 14)/* UnormShort555 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {6,IR(0, 0),IR(26126, 15)/* UnormInt101010 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {7,IR(0, 0),IR(26141, 11)/* SignedInt8 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {8,IR(0, 0),IR(26152, 12)/* SignedInt16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {9,IR(0, 0),IR(26164, 12)/* SignedInt32 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {10,IR(0, 0),IR(26176, 13)/* UnsignedInt8 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {11,IR(0, 0),IR(26189, 14)/* UnsignedInt16 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {12,IR(0, 0),IR(26203, 14)/* UnsignedInt32 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {13,IR(0, 0),IR(26217, 10)/* HalfFloat */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {14,IR(0, 0),IR(17409, 6)/* Float */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {15,IR(0, 0),IR(26227, 11)/* UnormInt24 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {16,IR(0, 0),IR(26238, 17)/* UnormInt101010_2 */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {17,IR(0, 0),IR(26255, 16)/* UnormInt10X6EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {19,IR(0, 0),IR(26271, 20)/* UnsignedIntRaw10EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {20,IR(0, 0),IR(26291, 20)/* UnsignedIntRaw12EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {21,IR(0, 0),IR(26311, 20)/* UnormInt2_101010EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {22,IR(0, 0),IR(26331, 19)/* UnsignedInt10X6EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {23,IR(0, 0),IR(26350, 19)/* UnsignedInt12X4EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {24,IR(0, 0),IR(26369, 19)/* UnsignedInt14X2EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {25,IR(0, 0),IR(26388, 16)/* UnormInt12X4EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {26,IR(0, 0),IR(26404, 16)/* UnormInt14X2EXT */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {0,IR(0, 0),IR(26420, 2)/* R */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {1,IR(0, 0),IR(26422, 2)/* A */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {2,IR(0, 0),IR(26424, 3)/* RG */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {3,IR(0, 0),IR(26427, 3)/* RA */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {4,IR(0, 0),IR(26430, 4)/* RGB */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {5,IR(0, 0),IR(26434, 5)/* RGBA */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {6,IR(0, 0),IR(26439, 5)/* BGRA */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {7,IR(0, 0),IR(26444, 5)/* ARGB */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {8,IR(0, 0),IR(26449, 10)/* Intensity */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {9,IR(0, 0),IR(26459, 10)/* Luminance */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {10,IR(0, 0),IR(26469, 3)/* Rx */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {11,IR(0, 0),IR(26472, 4)/* RGx */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {12,IR(0, 0),IR(26476, 5)/* RGBx */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {13,IR(0, 0),IR(26481, 6)/* Depth */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {14,IR(0, 0),IR(26487, 13)/* DepthStencil */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {15,IR(0, 0),IR(26500, 5)/* sRGB */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {16,IR(0, 0),IR(26505, 6)/* sRGBx */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {17,IR(0, 0),IR(26511, 6)/* sRGBA */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {18,IR(0, 0),IR(26517, 6)/* sBGRA */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {19,IR(0, 0),IR(26523, 5)/* ABGR */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {0,IR(0, 0),IR(26528, 28)/* InitOnDeviceReprogramALTERA */,IR(147, 1),IR(159, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {1,IR(0, 0),IR(26583, 24)/* InitOnDeviceResetALTERA */,IR(148, 1),IR(159, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {0,IR(0, 0),IR(26630, 7)/* NoWait */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {1,IR(0, 0),IR(26637, 11)/* WaitKernel */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {2,IR(0, 0),IR(26648, 14)/* WaitWorkGroup */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO
  {1,IR(0, 0),IR(26662, 12)/* CmdExecTime */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS
  {1,IR(0, 0),IR(26674, 13)/* MayUsePrintf */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS
  {0,IR(0, 0),IR(26687, 7)/* Export */,IR(0, 0),IR(96, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LINKAGE_TYPE
  {1,IR(0, 0),IR(26694, 7)/* Import */,IR(0, 0),IR(96, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LINKAGE_TYPE
  {2,IR(0, 0),IR(26701, 12)/* LinkOnceODR */,IR(0, 0),IR(96, 1),IR(218, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LINKAGE_TYPE
  {3,IR(0, 0),IR(26713, 8)/* WeakAMD */,IR(0, 0),IR(210, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LINKAGE_TYPE
  {0,IR(0, 0),IR(26721, 14)/* UncachedINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {1,IR(0, 0),IR(26735, 12)/* CachedINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {2,IR(0, 0),IR(26747, 15)/* StreamingINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {3,IR(0, 0),IR(26762, 25)/* InvalidateAfterReadINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {4,IR(0, 0),IR(26787, 17)/* ConstCachedINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {1,IR(0, 0),IR(26804, 7)/* Unroll */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {2,IR(0, 0),IR(26811, 11)/* DontUnroll */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {4,IR(0, 0),IR(26822, 19)/* DependencyInfinite */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {8,IR(0, 1),IR(26841, 17)/* DependencyLength */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,1),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {16,IR(0, 1),IR(26858, 14)/* MinIterations */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {32,IR(0, 1),IR(26872, 14)/* MaxIterations */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {64,IR(0, 1),IR(26886, 18)/* IterationMultiple */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {128,IR(0, 1),IR(26904, 10)/* PeelCount */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {256,IR(0, 1),IR(26914, 13)/* PartialCount */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,4),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {65536,IR(0, 1),IR(21312, 25)/* InitiationIntervalALTERA */,IR(107, 1),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {131072,IR(0, 1),IR(21361, 21)/* MaxConcurrencyALTERA */,IR(108, 1),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {262144,IR(0, 1),IR(26927, 22)/* DependencyArrayALTERA */,IR(149, 1),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {524288,IR(0, 1),IR(21402, 21)/* PipelineEnableALTERA */,IR(109, 1),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {1048576,IR(0, 1),IR(26970, 19)/* LoopCoalesceALTERA */,IR(150, 1),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {2097152,IR(0, 1),IR(27007, 22)/* MaxInterleavingALTERA */,IR(151, 1),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {4194304,IR(0, 1),IR(27050, 27)/* SpeculatedIterationsALTERA */,IR(152, 1),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {8388608,IR(0, 0),IR(27103, 15)/* NoFusionALTERA */,IR(153, 1),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {16777216,IR(0, 1),IR(27132, 16)/* LoopCountALTERA */,IR(154, 1),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {33554432,IR(0, 1),IR(27163, 27)/* MaxReinvocationDelayALTERA */,IR(155, 1),IR(211, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {268435456,IR(0, 1),IR(11661, 23)/* MultipleWaitQueuesQCOM */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_LOOP_CONTROL
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {1,IR(0, 0),IR(27216, 29)/* MatrixASignedComponentsINTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {2,IR(0, 0),IR(27245, 29)/* MatrixBSignedComponentsINTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {4,IR(0, 0),IR(27274, 21)/* MatrixCBFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {8,IR(0, 0),IR(27295, 26)/* MatrixResultBFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {16,IR(0, 0),IR(27321, 23)/* MatrixAPackedInt8INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {32,IR(0, 0),IR(27344, 23)/* MatrixBPackedInt8INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {64,IR(0, 0),IR(27367, 23)/* MatrixAPackedInt4INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {128,IR(0, 0),IR(27390, 23)/* MatrixBPackedInt4INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {256,IR(0, 0),IR(27413, 17)/* MatrixATF32INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {512,IR(0, 0),IR(27430, 17)/* MatrixBTF32INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {1024,IR(0, 0),IR(27447, 26)/* MatrixAPackedFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {2048,IR(0, 0),IR(27473, 26)/* MatrixBPackedFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {4096,IR(0, 0),IR(27499, 27)/* MatrixAPackedBFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {8192,IR(0, 0),IR(27526, 27)/* MatrixBPackedBFloat16INTEL */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {1,IR(0, 0),IR(18750, 9)/* Volatile */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {2,IR(0, 1),IR(27553, 8)/* Aligned */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {4,IR(0, 0),IR(26036, 12)/* Nontemporal */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {8,IR(4, 1),IR(27561, 21)/* MakePointerAvailable */,IR(156, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {16,IR(4, 1),IR(27606, 19)/* MakePointerVisible */,IR(157, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {32,IR(0, 0),IR(27647, 18)/* NonPrivatePointer */,IR(158, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {65536,IR(10, 1),IR(27686, 20)/* AliasScopeINTELMask */,IR(0, 0),IR(150, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {131072,IR(10, 1),IR(27706, 17)/* NoAliasINTELMask */,IR(0, 0),IR(150, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_ACCESS
  {0,IR(0, 0),IR(27723, 7)/* Simple */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_MODEL
  {1,IR(0, 0),IR(27730, 8)/* GLSL450 */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_MODEL
  {2,IR(0, 0),IR(27738, 7)/* OpenCL */,IR(0, 0),IR(0, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_MODEL
  {3,IR(0, 0),IR(27745, 7)/* Vulkan */,IR(159, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_MODEL
  {0,IR(0, 0),IR(27762, 8)/* Relaxed */,IR(160, 1),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {2,IR(0, 0),IR(27770, 8)/* Acquire */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {4,IR(0, 0),IR(27778, 8)/* Release */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {8,IR(0, 0),IR(27786, 15)/* AcquireRelease */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {16,IR(0, 0),IR(27801, 23)/* SequentiallyConsistent */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {64,IR(0, 0),IR(27824, 14)/* UniformMemory */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {128,IR(0, 0),IR(27838, 15)/* SubgroupMemory */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {256,IR(0, 0),IR(27853, 16)/* WorkgroupMemory */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {512,IR(0, 0),IR(27869, 21)/* CrossWorkgroupMemory */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {1024,IR(0, 0),IR(27890, 20)/* AtomicCounterMemory */,IR(0, 0),IR(85, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {2048,IR(0, 0),IR(27910, 12)/* ImageMemory */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {4096,IR(0, 0),IR(27922, 13)/* OutputMemory */,IR(161, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {8192,IR(0, 0),IR(27951, 14)/* MakeAvailable */,IR(162, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {16384,IR(0, 0),IR(27982, 12)/* MakeVisible */,IR(163, 1),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {32768,IR(0, 0),IR(18750, 9)/* Volatile */,IR(0, 0),IR(209, 1),IR(90, 1),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {0,IR(0, 0),IR(28009, 10)/* AutoINTEL */,IR(0, 0),IR(193, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS
  {0,IR(0, 0),IR(28019, 5)/* WRAP */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_OVERFLOW_MODES
  {1,IR(0, 0),IR(28024, 4)/* SAT */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_OVERFLOW_MODES
  {2,IR(0, 0),IR(28028, 9)/* SAT_ZERO */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_OVERFLOW_MODES
  {3,IR(0, 0),IR(28037, 8)/* SAT_SYM */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_OVERFLOW_MODES
  {0,IR(0, 0),IR(28045, 25)/* PackedVectorFormat4x8Bit */,IR(164, 1),IR(1, 0),IR(159, 1),SPV_SPIRV_VERSION_WORD(1,6),0xffffffffu}, // SPV_OPERAND_TYPE_PACKED_VECTOR_FORMAT
  {0,IR(0, 0),IR(28098, 4)/* TRN */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {1,IR(0, 0),IR(28102, 9)/* TRN_ZERO */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {2,IR(0, 0),IR(28111, 4)/* RND */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {3,IR(0, 0),IR(28115, 9)/* RND_ZERO */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {4,IR(0, 0),IR(28124, 8)/* RND_INF */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {5,IR(0, 0),IR(28132, 12)/* RND_MIN_INF */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {6,IR(0, 0),IR(28144, 9)/* RND_CONV */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {7,IR(0, 0),IR(28153, 13)/* RND_CONV_ODD */,IR(0, 0),IR(212, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {1,IR(0, 0),IR(28166, 25)/* RobustnessPerComponentNV */,IR(0, 0),IR(213, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {2,IR(0, 0),IR(28191, 23)/* RobustnessPerElementNV */,IR(0, 0),IR(213, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {0,IR(0, 0),IR(18264, 8)/* NoneKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {1,IR(0, 0),IR(28214, 10)/* OpaqueKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {2,IR(0, 0),IR(28224, 12)/* NoOpaqueKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {4,IR(0, 0),IR(28236, 23)/* TerminateOnFirstHitKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {8,IR(0, 0),IR(28259, 24)/* SkipClosestHitShaderKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {16,IR(0, 0),IR(28283, 27)/* CullBackFacingTrianglesKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {32,IR(0, 0),IR(28310, 28)/* CullFrontFacingTrianglesKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {64,IR(0, 0),IR(28338, 14)/* CullOpaqueKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {128,IR(0, 0),IR(28352, 16)/* CullNoOpaqueKHR */,IR(0, 0),IR(87, 2),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {256,IR(0, 0),IR(28368, 17)/* SkipTrianglesKHR */,IR(165, 1),IR(214, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {512,IR(0, 0),IR(28409, 13)/* SkipAABBsKHR */,IR(0, 0),IR(214, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {1024,IR(0, 0),IR(28422, 30)/* ForceOpacityMicromap2StateKHR */,IR(166, 1),IR(215, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_FLAGS
  {0,IR(0, 0),IR(28482, 41)/* RayQueryCandidateIntersectionTriangleKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE
  {1,IR(0, 0),IR(28523, 37)/* RayQueryCandidateIntersectionAABBKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE
  {0,IR(0, 0),IR(28560, 37)/* RayQueryCommittedIntersectionNoneKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {1,IR(0, 0),IR(28597, 41)/* RayQueryCommittedIntersectionTriangleKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {2,IR(0, 0),IR(28638, 42)/* RayQueryCommittedIntersectionGeneratedKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {0,IR(0, 0),IR(28680, 33)/* RayQueryCandidateIntersectionKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION
  {1,IR(0, 0),IR(28713, 33)/* RayQueryCommittedIntersectionKHR */,IR(0, 0),IR(97, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {1,IR(0, 0),IR(28746, 12)/* ClampToEdge */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {2,IR(0, 0),IR(28758, 6)/* Clamp */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {3,IR(0, 0),IR(28764, 7)/* Repeat */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {4,IR(0, 0),IR(28771, 15)/* RepeatMirrored */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {0,IR(0, 0),IR(28786, 8)/* Nearest */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE
  {1,IR(0, 0),IR(28794, 7)/* Linear */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE
  {0,IR(0, 0),IR(28801, 8)/* Unknown */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {1,IR(0, 0),IR(28809, 8)/* Rgba32f */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {2,IR(0, 0),IR(28817, 8)/* Rgba16f */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {3,IR(0, 0),IR(28825, 5)/* R32f */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {4,IR(0, 0),IR(28830, 6)/* Rgba8 */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {5,IR(0, 0),IR(28836, 11)/* Rgba8Snorm */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {6,IR(0, 0),IR(28847, 6)/* Rg32f */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {7,IR(0, 0),IR(28853, 6)/* Rg16f */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {8,IR(0, 0),IR(28859, 13)/* R11fG11fB10f */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {9,IR(0, 0),IR(28872, 5)/* R16f */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {10,IR(0, 0),IR(28877, 7)/* Rgba16 */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {11,IR(0, 0),IR(28884, 8)/* Rgb10A2 */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {12,IR(0, 0),IR(28892, 5)/* Rg16 */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {13,IR(0, 0),IR(28897, 4)/* Rg8 */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {14,IR(0, 0),IR(28901, 4)/* R16 */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {15,IR(0, 0),IR(28905, 3)/* R8 */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {16,IR(0, 0),IR(28908, 12)/* Rgba16Snorm */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {17,IR(0, 0),IR(28920, 10)/* Rg16Snorm */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {18,IR(0, 0),IR(28930, 9)/* Rg8Snorm */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {19,IR(0, 0),IR(28939, 9)/* R16Snorm */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {20,IR(0, 0),IR(28948, 8)/* R8Snorm */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {21,IR(0, 0),IR(28956, 8)/* Rgba32i */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {22,IR(0, 0),IR(28964, 8)/* Rgba16i */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {23,IR(0, 0),IR(28972, 7)/* Rgba8i */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {24,IR(0, 0),IR(28979, 5)/* R32i */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {25,IR(0, 0),IR(28984, 6)/* Rg32i */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {26,IR(0, 0),IR(28990, 6)/* Rg16i */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {27,IR(0, 0),IR(28996, 5)/* Rg8i */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {28,IR(0, 0),IR(29001, 5)/* R16i */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {29,IR(0, 0),IR(29006, 4)/* R8i */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {30,IR(0, 0),IR(29010, 9)/* Rgba32ui */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {31,IR(0, 0),IR(29019, 9)/* Rgba16ui */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {32,IR(0, 0),IR(29028, 8)/* Rgba8ui */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {33,IR(0, 0),IR(29036, 6)/* R32ui */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {34,IR(0, 0),IR(29042, 10)/* Rgb10a2ui */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {35,IR(0, 0),IR(29052, 7)/* Rg32ui */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {36,IR(0, 0),IR(29059, 7)/* Rg16ui */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {37,IR(0, 0),IR(29066, 6)/* Rg8ui */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {38,IR(0, 0),IR(29072, 6)/* R16ui */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {39,IR(0, 0),IR(29078, 5)/* R8ui */,IR(0, 0),IR(216, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {40,IR(0, 0),IR(29083, 6)/* R64ui */,IR(0, 0),IR(217, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {41,IR(0, 0),IR(29089, 5)/* R64i */,IR(0, 0),IR(217, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {0,IR(0, 0),IR(29094, 12)/* CrossDevice */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {1,IR(0, 0),IR(29106, 7)/* Device */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {2,IR(0, 0),IR(29113, 10)/* Workgroup */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {3,IR(0, 0),IR(29123, 9)/* Subgroup */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {4,IR(0, 0),IR(29132, 11)/* Invocation */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {5,IR(0, 0),IR(29143, 12)/* QueueFamily */,IR(167, 1),IR(209, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {6,IR(0, 0),IR(29170, 14)/* ShaderCallKHR */,IR(0, 0),IR(62, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_SCOPE_ID
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SELECTION_CONTROL
  {1,IR(0, 0),IR(29184, 8)/* Flatten */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SELECTION_CONTROL
  {2,IR(0, 0),IR(29192, 12)/* DontFlatten */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SELECTION_CONTROL
  {1,IR(0, 0),IR(29204, 29)/* IdentifierPossibleDuplicates */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_BUILD_IDENTIFIER_FLAGS
  {0,IR(0, 0),IR(17381, 12)/* Unspecified */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {1,IR(0, 0),IR(17393, 8)/* Address */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {2,IR(0, 0),IR(17401, 8)/* Boolean */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {3,IR(0, 0),IR(17409, 6)/* Float */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {4,IR(0, 0),IR(17415, 7)/* Signed */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {5,IR(0, 0),IR(17422, 11)/* SignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {6,IR(0, 0),IR(17433, 9)/* Unsigned */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {7,IR(0, 0),IR(17442, 13)/* UnsignedChar */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {0,IR(0, 0),IR(17455, 6)/* Class */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {1,IR(0, 0),IR(17461, 10)/* Structure */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {2,IR(0, 0),IR(17471, 6)/* Union */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {0,IR(0, 0),IR(17477, 15)/* ImportedModule */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY
  {1,IR(0, 0),IR(17492, 20)/* ImportedDeclaration */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {1,IR(0, 0),IR(17517, 16)/* FlagIsProtected */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {2,IR(0, 0),IR(17533, 14)/* FlagIsPrivate */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {3,IR(0, 0),IR(17547, 13)/* FlagIsPublic */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {4,IR(0, 0),IR(17560, 12)/* FlagIsLocal */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {8,IR(0, 0),IR(17572, 17)/* FlagIsDefinition */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {16,IR(0, 0),IR(17589, 12)/* FlagFwdDecl */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {32,IR(0, 0),IR(17601, 15)/* FlagArtificial */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {64,IR(0, 0),IR(17616, 13)/* FlagExplicit */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {128,IR(0, 0),IR(17629, 15)/* FlagPrototyped */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {256,IR(0, 0),IR(17644, 18)/* FlagObjectPointer */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {512,IR(0, 0),IR(17662, 17)/* FlagStaticMember */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {1024,IR(0, 0),IR(17679, 21)/* FlagIndirectVariable */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {2048,IR(0, 0),IR(17700, 20)/* FlagLValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {4096,IR(0, 0),IR(17720, 20)/* FlagRValueReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {8192,IR(0, 0),IR(17740, 16)/* FlagIsOptimized */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {16384,IR(0, 0),IR(17756, 16)/* FlagIsEnumClass */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {32768,IR(0, 0),IR(17772, 20)/* FlagTypePassByValue */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {65536,IR(0, 0),IR(17792, 24)/* FlagTypePassByReference */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {131072,IR(0, 0),IR(29233, 26)/* FlagUnknownPhysicalLayout */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {0,IR(0, 0),IR(17816, 6)/* Deref */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {1,IR(0, 0),IR(17822, 5)/* Plus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {2,IR(0, 0),IR(17827, 6)/* Minus */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {3,IR(10, 1),IR(17866, 11)/* PlusUconst */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {4,IR(36, 2),IR(17877, 9)/* BitPiece */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {5,IR(0, 0),IR(17886, 5)/* Swap */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {6,IR(0, 0),IR(17891, 7)/* Xderef */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {7,IR(0, 0),IR(17898, 11)/* StackValue */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {8,IR(10, 1),IR(17909, 7)/* Constu */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {9,IR(36, 2),IR(17916, 9)/* Fragment */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {0,IR(0, 0),IR(17925, 10)/* ConstType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {1,IR(0, 0),IR(17935, 13)/* VolatileType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {2,IR(0, 0),IR(17948, 13)/* RestrictType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {3,IR(0, 0),IR(17961, 11)/* AtomicType */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1, 0),0xffffffffu}, // SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {0,IR(0, 0),IR(28801, 8)/* Unknown */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {1,IR(0, 0),IR(29259, 5)/* ESSL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {2,IR(0, 0),IR(29264, 5)/* GLSL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {3,IR(0, 0),IR(29269, 9)/* OpenCL_C */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {4,IR(0, 0),IR(29278, 11)/* OpenCL_CPP */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {5,IR(0, 0),IR(29289, 5)/* HLSL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {6,IR(0, 0),IR(29294, 15)/* CPP_for_OpenCL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {7,IR(0, 0),IR(29309, 5)/* SYCL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {8,IR(0, 0),IR(29314, 7)/* HERO_C */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {9,IR(0, 0),IR(29321, 5)/* NZSL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {10,IR(0, 0),IR(29326, 5)/* WGSL */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {11,IR(0, 0),IR(29331, 6)/* Slang */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {12,IR(0, 0),IR(29337, 4)/* Zig */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {13,IR(0, 0),IR(29341, 5)/* Rust */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {14,IR(0, 0),IR(29346, 5)/* Pred */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {15,IR(0, 0),IR(29351, 9)/* ApilaJai */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {0,IR(0, 0),IR(29360, 16)/* UniformConstant */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {1,IR(0, 0),IR(29376, 6)/* Input */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {2,IR(0, 0),IR(18801, 8)/* Uniform */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {3,IR(0, 0),IR(29382, 7)/* Output */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {4,IR(0, 0),IR(29113, 10)/* Workgroup */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5,IR(0, 0),IR(29389, 15)/* CrossWorkgroup */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {6,IR(0, 0),IR(29404, 8)/* Private */,IR(0, 0),IR(218, 2),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {7,IR(0, 0),IR(29412, 9)/* Function */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {8,IR(0, 0),IR(29421, 8)/* Generic */,IR(0, 0),IR(220, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {9,IR(0, 0),IR(29429, 13)/* PushConstant */,IR(0, 0),IR(3, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {10,IR(0, 0),IR(29442, 14)/* AtomicCounter */,IR(0, 0),IR(85, 1),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {11,IR(0, 0),IR(29456, 6)/* Image */,IR(0, 0),IR(1, 0),IR(0, 0),SPV_SPIRV_VERSION_WORD(1,0),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {12,IR(0, 0),IR(29462, 14)/* StorageBuffer */,IR(0, 0),IR(3, 1),IR(219, 2),SPV_SPIRV_VERSION_WORD(1,3),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {4172,IR(0, 0),IR(29476, 13)/* TileImageEXT */,IR(0, 0),IR(162, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {4491,IR(0, 0),IR(29489, 19)/* TileAttachmentQCOM */,IR(0, 0),IR(41, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5068,IR(0, 0),IR(29508, 16)/* NodePayloadAMDX */,IR(0, 0),IR(43, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5328,IR(0, 0),IR(29524, 16)/* CallableDataKHR */,IR(168, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5329,IR(0, 0),IR(29555, 24)/* IncomingCallableDataKHR */,IR(169, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5338,IR(0, 0),IR(29602, 14)/* RayPayloadKHR */,IR(170, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5339,IR(0, 0),IR(29629, 16)/* HitAttributeKHR */,IR(171, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5342,IR(0, 0),IR(29660, 22)/* IncomingRayPayloadKHR */,IR(172, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5343,IR(0, 0),IR(29703, 22)/* ShaderRecordBufferKHR */,IR(173, 1),IR(56, 2),IR(24, 2),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5349,IR(0, 0),IR(29746, 22)/* PhysicalStorageBuffer */,IR(174, 1),IR(2, 1),IR(0, 2),SPV_SPIRV_VERSION_WORD(1,5),0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5385,IR(0, 0),IR(29793, 21)/* HitObjectAttributeNV */,IR(0, 0),IR(138, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5402,IR(0, 0),IR(29814, 24)/* TaskPayloadWorkgroupEXT */,IR(0, 0),IR(55, 1),IR(23, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5411,IR(0, 0),IR(29838, 22)/* HitObjectAttributeEXT */,IR(0, 0),IR(139, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5605,IR(0, 0),IR(29860, 17)/* CodeSectionINTEL */,IR(0, 0),IR(221, 1),IR(116, 1),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5936,IR(0, 0),IR(29877, 17)/* DeviceOnlyALTERA */,IR(175, 1),IR(222, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {5937,IR(0, 0),IR(29910, 15)/* HostOnlyALTERA */,IR(176, 1),IR(222, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORAGE_CLASS
  {0,IR(0, 0),IR(26721, 14)/* UncachedINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {1,IR(0, 0),IR(29939, 18)/* WriteThroughINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {2,IR(0, 0),IR(29957, 15)/* WriteBackINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {3,IR(0, 0),IR(26747, 15)/* StreamingINTEL */,IR(0, 0),IR(160, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {0,IR(0, 0),IR(17512, 5)/* None */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {1,IR(10, 1),IR(29972, 11)/* TensorView */,IR(0, 0),IR(223, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {2,IR(10, 1),IR(29983, 11)/* DecodeFunc */,IR(0, 0),IR(110, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {4,IR(10, 1),IR(29994, 17)/* DecodeVectorFunc */,IR(0, 0),IR(224, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {0,IR(0, 0),IR(30011, 10)/* Undefined */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {1,IR(0, 0),IR(18759, 9)/* Constant */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {2,IR(0, 0),IR(28746, 12)/* ClampToEdge */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {3,IR(0, 0),IR(28764, 7)/* Repeat */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {4,IR(0, 0),IR(28771, 15)/* RepeatMirrored */,IR(0, 0),IR(1, 0),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {0,IR(0, 0),IR(30021, 8)/* NoneARM */,IR(0, 0),IR(225, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {1,IR(0, 0),IR(30029, 15)/* NontemporalARM */,IR(0, 0),IR(225, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {2,IR(10, 1),IR(30044, 20)/* OutOfBoundsValueARM */,IR(0, 0),IR(225, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {4,IR(10, 1),IR(30064, 24)/* MakeElementAvailableARM */,IR(0, 0),IR(225, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {8,IR(10, 1),IR(30088, 22)/* MakeElementVisibleARM */,IR(0, 0),IR(225, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {16,IR(0, 0),IR(30110, 21)/* NonPrivateElementARM */,IR(0, 0),IR(225, 1),IR(0, 0),0xffffffffu,0xffffffffu}, // SPV_OPERAND_TYPE_TENSOR_OPERANDS
}};

// Maps an operand kind to possible operands for that kind.
// The result is an IndexRange into kOperandsByValue, and the operands
// are sorted by value within that span.
// An optional variant of a kind maps to the details for the corresponding
// concrete operand kind.
IndexRange OperandByValueRangeForKind(spv_operand_type_t type) {
  switch(type) {
    case SPV_OPERAND_TYPE_ACCESS_QUALIFIER: return IR(0, 3);
    case SPV_OPERAND_TYPE_ADDRESSING_MODEL: return IR(3, 4);
    case SPV_OPERAND_TYPE_BUILT_IN: return IR(7, 130);
    case SPV_OPERAND_TYPE_CAPABILITY: return IR(137, 318);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(455, 8);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE: return IR(463, 3);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY: return IR(466, 2);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS: return IR(468, 19);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION: return IR(487, 10);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER: return IR(497, 4);
    case SPV_OPERAND_TYPE_COMPONENT_TYPE: return IR(501, 15);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT: return IR(516, 4);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS: return IR(520, 6);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE: return IR(526, 3);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE: return IR(529, 3);
    case SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT: return IR(532, 4);
    case SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(536, 8);
    case SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE: return IR(544, 3);
    case SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS: return IR(547, 16);
    case SPV_OPERAND_TYPE_DEBUG_OPERATION: return IR(563, 9);
    case SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER: return IR(572, 3);
    case SPV_OPERAND_TYPE_DECORATION: return IR(575, 152);
    case SPV_OPERAND_TYPE_DIMENSIONALITY: return IR(727, 8);
    case SPV_OPERAND_TYPE_EXECUTION_MODE: return IR(735, 101);
    case SPV_OPERAND_TYPE_EXECUTION_MODEL: return IR(836, 17);
    case SPV_OPERAND_TYPE_FPDENORM_MODE: return IR(853, 2);
    case SPV_OPERAND_TYPE_FPENCODING: return IR(855, 8);
    case SPV_OPERAND_TYPE_FPOPERATION_MODE: return IR(863, 2);
    case SPV_OPERAND_TYPE_FP_FAST_MATH_MODE: return IR(865, 9);
    case SPV_OPERAND_TYPE_FP_ROUNDING_MODE: return IR(874, 4);
    case SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE: return IR(878, 4);
    case SPV_OPERAND_TYPE_FUNCTION_CONTROL: return IR(882, 6);
    case SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE: return IR(888, 9);
    case SPV_OPERAND_TYPE_GATHER_MODES: return IR(897, 4);
    case SPV_OPERAND_TYPE_GROUP_OPERATION: return IR(901, 7);
    case SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER: return IR(908, 4);
    case SPV_OPERAND_TYPE_IMAGE: return IR(912, 17);
    case SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE: return IR(929, 26);
    case SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER: return IR(955, 20);
    case SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER: return IR(975, 2);
    case SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS: return IR(977, 3);
    case SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO: return IR(980, 2);
    case SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS: return IR(982, 2);
    case SPV_OPERAND_TYPE_LINKAGE_TYPE: return IR(984, 4);
    case SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL: return IR(988, 5);
    case SPV_OPERAND_TYPE_LOOP_CONTROL: return IR(993, 21);
    case SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS: return IR(1014, 15);
    case SPV_OPERAND_TYPE_MEMORY_ACCESS: return IR(1029, 9);
    case SPV_OPERAND_TYPE_MEMORY_MODEL: return IR(1038, 4);
    case SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID: return IR(1042, 15);
    case SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS: return IR(1057, 1);
    case SPV_OPERAND_TYPE_OVERFLOW_MODES: return IR(1058, 4);
    case SPV_OPERAND_TYPE_PACKED_VECTOR_FORMAT: return IR(1062, 1);
    case SPV_OPERAND_TYPE_QUANTIZATION_MODES: return IR(1063, 8);
    case SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS: return IR(1071, 3);
    case SPV_OPERAND_TYPE_RAY_FLAGS: return IR(1074, 12);
    case SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE: return IR(1086, 2);
    case SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE: return IR(1088, 3);
    case SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION: return IR(1091, 2);
    case SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE: return IR(1093, 5);
    case SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE: return IR(1098, 2);
    case SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT: return IR(1100, 42);
    case SPV_OPERAND_TYPE_SCOPE_ID: return IR(1142, 7);
    case SPV_OPERAND_TYPE_SELECTION_CONTROL: return IR(1149, 3);
    case SPV_OPERAND_TYPE_SHDEBUG100_BUILD_IDENTIFIER_FLAGS: return IR(1152, 1);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(1153, 8);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE: return IR(1161, 3);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY: return IR(1164, 2);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS: return IR(1166, 20);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION: return IR(1186, 10);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER: return IR(1196, 4);
    case SPV_OPERAND_TYPE_SOURCE_LANGUAGE: return IR(1200, 16);
    case SPV_OPERAND_TYPE_STORAGE_CLASS: return IR(1216, 29);
    case SPV_OPERAND_TYPE_STORE_CACHE_CONTROL: return IR(1245, 4);
    case SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS: return IR(1249, 4);
    case SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE: return IR(1253, 5);
    case SPV_OPERAND_TYPE_TENSOR_OPERANDS: return IR(1258, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_IMAGE: return IR(912, 17);
    case SPV_OPERAND_TYPE_OPTIONAL_ACCESS_QUALIFIER: return IR(0, 3);
    case SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS: return IR(1029, 9);
    case SPV_OPERAND_TYPE_OPTIONAL_PACKED_VECTOR_FORMAT: return IR(1062, 1);
    case SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS: return IR(520, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS: return IR(1014, 15);
    case SPV_OPERAND_TYPE_OPTIONAL_RAW_ACCESS_CHAIN_OPERANDS: return IR(1071, 3);
    case SPV_OPERAND_TYPE_OPTIONAL_FPENCODING: return IR(855, 8);
    case SPV_OPERAND_TYPE_OPTIONAL_TENSOR_OPERANDS: return IR(1258, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_CAPABILITY: return IR(137, 318);
    default: break;
  }
  return IR(0,0);
}

// Operand names and index into kOperandsByValue, ordered by (operand kind, name)
// The fields in order are:
//   name, either the primary name or an alias, indexing into kStrings
//   index into the kOperandsByValue array
static const std::array<NameIndex, 1445> kOperandNames{{
  {IR(6103, 9), 0}, // 0 ReadOnly in SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {IR(6129, 10), 2}, // 1 ReadWrite in SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {IR(6119, 10), 1}, // 2 WriteOnly in SPV_OPERAND_TYPE_ACCESS_QUALIFIER
  {IR(6139, 8), 3}, // 3 Logical in SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {IR(6147, 11), 4}, // 4 Physical32 in SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {IR(6168, 11), 5}, // 5 Physical64 in SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {IR(6179, 24), 6}, // 6 PhysicalStorageBuffer64 in SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {IR(6203, 27), 6}, // 7 PhysicalStorageBuffer64EXT in SPV_OPERAND_TYPE_ADDRESSING_MODEL
  {IR(8229, 13), 95}, // 8 BaryCoordKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8242, 12), 95}, // 9 BaryCoordNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7508, 20), 68}, // 10 BaryCoordNoPerspAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7528, 28), 69}, // 11 BaryCoordNoPerspCentroidAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8277, 20), 96}, // 12 BaryCoordNoPerspKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8297, 19), 96}, // 13 BaryCoordNoPerspNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7556, 26), 70}, // 14 BaryCoordNoPerspSampleAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7653, 22), 74}, // 15 BaryCoordPullModelAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7582, 19), 71}, // 16 BaryCoordSmoothAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7601, 27), 72}, // 17 BaryCoordSmoothCentroidAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7628, 25), 73}, // 18 BaryCoordSmoothSampleAMD in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7312, 13), 59}, // 19 BaseInstance in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7286, 11), 58}, // 20 BaseVertex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6287, 13), 9}, // 21 ClipDistance in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8136, 22), 90}, // 22 ClipDistancePerViewNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9435, 12), 134}, // 23 ClusterIDNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7050, 13), 49}, // 24 CoreCountARM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7024, 10), 48}, // 25 CoreIDARM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7063, 13), 50}, // 26 CoreMaxIDARM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6300, 13), 10}, // 27 CullDistance in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8158, 22), 91}, // 28 CullDistancePerViewNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9488, 12), 135}, // 29 CullMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8484, 17), 102}, // 30 CullPrimitiveEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8888, 17), 116}, // 31 CurrentRayTimeNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9515, 33), 136}, // 32 DeviceBarrierExecutionValidINTEL in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9548, 24), 136}, // 33 DeviceBarrierValidINTEL in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7382, 12), 62}, // 34 DeviceIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7325, 10), 60}, // 35 DrawIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6814, 22), 37}, // 36 EnqueuedWorkgroupSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6584, 10), 21}, // 37 FragCoord in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6670, 10), 27}, // 38 FragDepth in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8362, 23), 98}, // 39 FragInvocationCountEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8316, 12), 97}, // 40 FragSizeEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7675, 18), 75}, // 41 FragStencilRefEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8328, 15), 97}, // 42 FragmentSizeNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6605, 12), 23}, // 43 FrontFacing in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8048, 16), 86}, // 44 FullyCoveredEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6755, 19), 33}, // 45 GlobalInvocationId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6849, 15), 39}, // 46 GlobalLinearId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6836, 13), 38}, // 47 GlobalOffset in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6803, 11), 36}, // 48 GlobalSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6680, 17), 28}, // 49 HelperInvocation in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7822, 21), 80}, // 50 HitInstanceLevelAMDX in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9190, 11), 123}, // 51 HitIsLSSNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9148, 14), 122}, // 52 HitIsSphereNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9370, 33), 131}, // 53 HitKindBackFacingMicroTriangleNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9336, 34), 130}, // 54 HitKindFrontFacingMicroTriangleNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8867, 11), 115}, // 55 HitKindKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8878, 10), 115}, // 56 HitKindNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9318, 18), 129}, // 57 HitLSSPositionsNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9421, 14), 133}, // 58 HitLSSRadiiNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9052, 37), 119}, // 59 HitMicroTriangleVertexBarycentricsNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8985, 34), 118}, // 60 HitMicroTriangleVertexPositionsNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9240, 20), 124}, // 61 HitSpherePositionNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9403, 18), 132}, // 62 HitSphereRadiusNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8860, 7), 114}, // 63 HitTNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8928, 30), 117}, // 64 HitTriangleVertexPositionsKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9089, 20), 120}, // 65 IncomingRayFlagsKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9109, 19), 120}, // 66 IncomingRayFlagsNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8749, 23), 111}, // 67 InstanceCustomIndexKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8772, 22), 111}, // 68 InstanceCustomIndexNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6322, 11), 12}, // 69 InstanceId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7010, 14), 47}, // 70 InstanceIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6423, 13), 14}, // 71 InvocationId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8385, 22), 98}, // 72 InvocationsPerPixelNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8501, 12), 103}, // 73 LaunchIdKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8513, 11), 103}, // 74 LaunchIdNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8524, 14), 104}, // 75 LaunchSizeKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8538, 13), 104}, // 76 LaunchSizeNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6436, 6), 15}, // 77 Layer in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8180, 15), 92}, // 78 LayerPerViewNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6737, 18), 32}, // 79 LocalInvocationId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6774, 21), 34}, // 80 LocalInvocationIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8195, 16), 93}, // 81 MeshViewCountNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8211, 18), 94}, // 82 MeshViewIndicesNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6940, 21), 43}, // 83 NumEnqueuedSubgroups in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6927, 13), 42}, // 84 NumSubgroups in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6697, 14), 29}, // 85 NumWorkgroups in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8664, 22), 108}, // 86 ObjectRayDirectionKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8686, 21), 108}, // 87 ObjectRayDirectionNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8627, 19), 107}, // 88 ObjectRayOriginKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8646, 18), 107}, // 89 ObjectRayOriginNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8794, 17), 112}, // 90 ObjectToWorldKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8811, 16), 112}, // 91 ObjectToWorldNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6570, 14), 20}, // 92 PatchVertices in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6594, 11), 22}, // 93 PointCoord in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6277, 10), 8}, // 94 PointSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6261, 9), 7}, // 95 Position in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7988, 18), 84}, // 96 PositionPerViewNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8100, 17), 88}, // 97 PrimitiveCountNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6333, 12), 13}, // 98 PrimitiveId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8117, 19), 89}, // 99 PrimitiveIndicesNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8432, 24), 100}, // 100 PrimitiveLineIndicesEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8407, 25), 99}, // 101 PrimitivePointIndicesEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7335, 24), 61}, // 102 PrimitiveShadingRateKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8456, 28), 101}, // 103 PrimitiveTriangleIndicesEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9128, 20), 121}, // 104 RayGeometryIndexKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8728, 11), 110}, // 105 RayTmaxKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8739, 10), 110}, // 106 RayTmaxNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8707, 11), 109}, // 107 RayTminKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8718, 10), 109}, // 108 RayTminNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7710, 29), 76}, // 109 RemainingRecursionLevelsAMDX in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7806, 16), 79}, // 110 ResourceHeapEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9292, 10), 126}, // 111 SMCountNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9311, 7), 128}, // 112 SMIDNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6617, 9), 24}, // 113 SampleId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6659, 11), 26}, // 114 SampleMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6644, 15), 25}, // 115 SamplePosition in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7773, 15), 78}, // 116 SamplerHeapEXT in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7925, 20), 82}, // 117 SecondaryPositionNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7964, 24), 83}, // 118 SecondaryViewportMaskNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7757, 16), 77}, // 119 ShaderIndexAMDX in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7426, 15), 64}, // 120 ShadingRateKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7099, 15), 53}, // 121 SubgroupEqMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7114, 18), 53}, // 122 SubgroupEqMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7154, 15), 54}, // 123 SubgroupGeMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7169, 18), 54}, // 124 SubgroupGeMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7187, 15), 55}, // 125 SubgroupGtMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7202, 18), 55}, // 126 SubgroupGtMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6961, 11), 44}, // 127 SubgroupId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7220, 15), 56}, // 128 SubgroupLeMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7235, 18), 56}, // 129 SubgroupLeMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6972, 26), 45}, // 130 SubgroupLocalInvocationId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7253, 15), 57}, // 131 SubgroupLtMask in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7268, 18), 57}, // 132 SubgroupLtMaskKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6911, 16), 41}, // 133 SubgroupMaxSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6864, 13), 40}, // 134 SubgroupSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8088, 12), 87}, // 135 TaskCountNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6560, 10), 19}, // 136 TessCoord in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6545, 15), 18}, // 137 TessLevelInner in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6530, 15), 17}, // 138 TessLevelOuter in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7490, 18), 67}, // 139 TileApronSizeQCOM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7472, 18), 66}, // 140 TileDimensionQCOM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7441, 15), 65}, // 141 TileOffsetQCOM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6313, 9), 11}, // 142 VertexId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6998, 12), 46}, // 143 VertexIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7406, 10), 63}, // 144 ViewIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6482, 14), 16}, // 145 ViewportIndex in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7889, 15), 81}, // 146 ViewportMaskNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8026, 22), 85}, // 147 ViewportMaskPerViewNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7076, 10), 51}, // 148 WarpIDARM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9302, 9), 127}, // 149 WarpIDNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(7086, 13), 52}, // 150 WarpMaxIDARM in SPV_OPERAND_TYPE_BUILT_IN
  {IR(9260, 13), 125}, // 151 WarpsPerSMNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6795, 8), 35}, // 152 WorkDim in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6725, 12), 31}, // 153 WorkgroupId in SPV_OPERAND_TYPE_BUILT_IN
  {IR(6711, 14), 30}, // 154 WorkgroupSize in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8586, 21), 106}, // 155 WorldRayDirectionKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8607, 20), 106}, // 156 WorldRayDirectionNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8551, 18), 105}, // 157 WorldRayOriginKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8569, 17), 105}, // 158 WorldRayOriginNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8827, 17), 113}, // 159 WorldToObjectKHR in SPV_OPERAND_TYPE_BUILT_IN
  {IR(8844, 16), 113}, // 160 WorldToObjectNV in SPV_OPERAND_TYPE_BUILT_IN
  {IR(11962, 9), 278}, // 161 AbortKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6158, 10), 141}, // 162 Addresses in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15450, 35), 387}, // 163 ArbitraryPrecisionFixedPointALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15485, 34), 387}, // 164 ArbitraryPrecisionFixedPointINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14922, 38), 375}, // 165 ArbitraryPrecisionFloatingPointALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14960, 37), 375}, // 166 ArbitraryPrecisionFloatingPointINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14857, 33), 374}, // 167 ArbitraryPrecisionIntegersALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14890, 32), 374}, // 168 ArbitraryPrecisionIntegersINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16202, 19), 413}, // 169 ArithmeticFenceEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14495, 9), 360}, // 170 AsmINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16922, 23), 436}, // 171 AtomicBFloat16AddINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17039, 29), 441}, // 172 AtomicBFloat16LoadStoreINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16945, 26), 437}, // 173 AtomicBFloat16MinMaxINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16103, 20), 409}, // 174 AtomicFloat16AddEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14550, 23), 363}, // 175 AtomicFloat16MinMaxEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13796, 22), 332}, // 176 AtomicFloat16VectorNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16019, 20), 405}, // 177 AtomicFloat32AddEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14504, 23), 361}, // 178 AtomicFloat32MinMaxEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16039, 20), 406}, // 179 AtomicFloat64AddEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14527, 23), 362}, // 180 AtomicFloat64MinMaxEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16989, 32), 439}, // 181 AtomicInt16CompareExchangeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9744, 14), 157}, // 182 AtomicStorage in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11201, 17), 238}, // 183 AtomicStorageOps in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16676, 22), 427}, // 184 BFloat16ArithmeticEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16144, 24), 411}, // 185 BFloat16ConversionINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11933, 29), 277}, // 186 BFloat16CooperativeMatrixKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11911, 22), 276}, // 187 BFloat16DotProductKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11625, 19), 259}, // 188 BFloat16MulAddQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11895, 16), 275}, // 189 BFloat16TypeKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17219, 20), 449}, // 190 BindlessImagesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13733, 18), 329}, // 191 BindlessTextureNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15914, 16), 400}, // 192 BitInstructions in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10852, 18), 222}, // 193 BitcastExtractEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15652, 20), 391}, // 194 BlockingPipesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15672, 19), 391}, // 195 BlockingPipesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17180, 19), 447}, // 196 CacheControlsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6287, 13), 167}, // 197 ClipDistance in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13335, 32), 317}, // 198 ComputeDerivativeGroupLinearKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13367, 31), 317}, // 199 ComputeDerivativeGroupLinearNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12185, 31), 296}, // 200 ComputeDerivativeGroupQuadsKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12216, 30), 296}, // 201 ComputeDerivativeGroupQuadsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11971, 16), 280}, // 202 ConstantDataKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14134, 30), 345}, // 203 CooperativeMatrixBlockLoadsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11570, 32), 257}, // 204 CooperativeMatrixConversionQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13893, 32), 340}, // 205 CooperativeMatrixConversionsEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13986, 31), 342}, // 206 CooperativeMatrixConversionsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14245, 32), 350}, // 207 CooperativeMatrixDecodeVectorNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14192, 34), 348}, // 208 CooperativeMatrixGetCoordinateEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10779, 21), 398}, // 209 CooperativeMatrixKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10714, 28), 215}, // 210 CooperativeMatrixLayoutsARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13423, 20), 319}, // 211 CooperativeMatrixNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14017, 41), 343}, // 212 CooperativeMatrixPerElementOperationsEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14058, 40), 343}, // 213 CooperativeMatrixPerElementOperationsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13925, 31), 341}, // 214 CooperativeMatrixReductionsEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13956, 30), 341}, // 215 CooperativeMatrixReductionsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14098, 36), 344}, // 216 CooperativeMatrixTensorAddressingNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13776, 20), 331}, // 217 CooperativeVectorNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14164, 28), 346}, // 218 CooperativeVectorTrainingNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7034, 16), 207}, // 219 CoreBuiltinsARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6300, 13), 168}, // 220 CullDistance in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16123, 21), 410}, // 221 DebugInfoModuleINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13546, 25), 324}, // 222 DemoteToHelperInvocation in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13571, 28), 324}, // 223 DemoteToHelperInvocationEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11340, 18), 244}, // 224 DenormFlushToZero in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11325, 15), 243}, // 225 DenormPreserve in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10191, 18), 186}, // 226 DerivativeControl in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7788, 18), 279}, // 227 DescriptorHeapEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9572, 19), 420}, // 228 DeviceBarrierINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9715, 14), 155}, // 229 DeviceEnqueue in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7394, 12), 234}, // 230 DeviceGroup in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13599, 23), 325}, // 231 DisplacementMicromapNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15865, 11), 396}, // 232 DotProduct in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17305, 27), 452}, // 233 DotProductBFloat16AccVALVE in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17272, 33), 451}, // 234 DotProductFloat16AccFloat16VALVE in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17239, 33), 450}, // 235 DotProductFloat16AccFloat32VALVE in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17332, 32), 453}, // 236 DotProductFloat8AccFloat32VALVE in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15759, 22), 394}, // 237 DotProductInput4x8Bit in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15781, 25), 394}, // 238 DotProductInput4x8BitKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15806, 28), 395}, // 239 DotProductInput4x8BitPacked in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15834, 31), 395}, // 240 DotProductInput4x8BitPackedKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15718, 19), 393}, // 241 DotProductInputAll in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15737, 22), 393}, // 242 DotProductInputAllKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15876, 14), 396}, // 243 DotProductKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7297, 15), 225}, // 244 DrawParameters in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14607, 16), 366}, // 245 ExpectAssumeKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15970, 7), 403}, // 246 FMAKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14837, 20), 373}, // 247 FPFastMathModeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16410, 29), 419}, // 248 FPGAArgumentInterfacesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16439, 28), 419}, // 249 FPGAArgumentInterfacesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15401, 25), 386}, // 250 FPGABufferLocationALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15426, 24), 386}, // 251 FPGABufferLocationINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15169, 28), 381}, // 252 FPGAClusterAttributesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15197, 27), 381}, // 253 FPGAClusterAttributesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16221, 30), 414}, // 254 FPGAClusterAttributesV2ALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16251, 29), 414}, // 255 FPGAClusterAttributesV2INTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15253, 21), 383}, // 256 FPGADSPControlALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15274, 20), 383}, // 257 FPGADSPControlINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15320, 41), 385}, // 258 FPGAInvocationPipeliningAttributesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15361, 40), 385}, // 259 FPGAInvocationPipeliningAttributesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15094, 26), 379}, // 260 FPGAKernelAttributesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16280, 28), 415}, // 261 FPGAKernelAttributesv2INTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16361, 25), 418}, // 262 FPGALatencyControlALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16386, 24), 418}, // 263 FPGALatencyControlINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15027, 23), 377}, // 264 FPGALoopControlsALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15050, 22), 377}, // 265 FPGALoopControlsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15120, 25), 380}, // 266 FPGAMemoryAccessesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15145, 24), 380}, // 267 FPGAMemoryAccessesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14784, 27), 372}, // 268 FPGAMemoryAttributesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14811, 26), 372}, // 269 FPGAMemoryAttributesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15691, 14), 392}, // 270 FPGARegALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15705, 13), 392}, // 271 FPGARegINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16345, 16), 417}, // 272 FPMaxErrorINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9629, 8), 146}, // 273 Float16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9615, 14), 145}, // 274 Float16Buffer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11735, 16), 264}, // 275 Float16ImageAMD in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10810, 10), 219}, // 276 Float4EXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9637, 8), 147}, // 277 Float64 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10800, 10), 218}, // 278 Float6EXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10752, 27), 217}, // 279 Float8CooperativeMatrixEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10742, 10), 216}, // 280 Float8EXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10820, 22), 220}, // 281 Float8UnsignedE8M0EXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15955, 15), 402}, // 282 FloatControls2 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16596, 26), 424}, // 283 FloatConversionsFToFINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16622, 26), 425}, // 284 FloatConversionsFToSINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14403, 23), 356}, // 285 FloatingPointModeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8254, 23), 295}, // 286 FragmentBarycentricKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12163, 22), 295}, // 287 FragmentBarycentricNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8343, 19), 297}, // 288 FragmentDensityEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8064, 24), 291}, // 289 FragmentFullyCoveredEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11773, 16), 266}, // 290 FragmentMaskAMD in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13514, 32), 323}, // 291 FragmentShaderPixelInterlockEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13443, 33), 320}, // 292 FragmentShaderSampleInterlockEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13476, 38), 321}, // 293 FragmentShaderShadingRateInterlockEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7359, 23), 223}, // 294 FragmentShadingRateKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14758, 26), 371}, // 295 FunctionFloatControlINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14449, 22), 358}, // 296 FunctionPointersINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16900, 22), 435}, // 297 FunctionVariantsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10036, 15), 173}, // 298 GenericPointer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6345, 9), 139}, // 299 Geometry in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9786, 18), 160}, // 300 GeometryPointSize in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12091, 28), 286}, // 301 GeometryShaderPassthroughNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10249, 16), 189}, // 302 GeometryStreams in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16497, 36), 422}, // 303 GlobalVariableFPGADecorationsALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16533, 35), 422}, // 304 GlobalVariableFPGADecorationsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16467, 30), 421}, // 305 GlobalVariableHostAccessINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10705, 9), 214}, // 306 GraphARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6877, 16), 196}, // 307 GroupNonUniform in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10388, 26), 198}, // 308 GroupNonUniformArithmetic in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7132, 22), 199}, // 309 GroupNonUniformBallot in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10468, 25), 202}, // 310 GroupNonUniformClustered in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12260, 30), 298}, // 311 GroupNonUniformPartitionedEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12290, 29), 298}, // 312 GroupNonUniformPartitionedNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10493, 20), 203}, // 313 GroupNonUniformQuad in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15930, 25), 401}, // 314 GroupNonUniformRotateKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10414, 23), 200}, // 315 GroupNonUniformShuffle in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10437, 31), 201}, // 316 GroupNonUniformShuffleRelative in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10368, 20), 197}, // 317 GroupNonUniformVote in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17102, 26), 444}, // 318 GroupUniformArithmeticKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9708, 7), 154}, // 319 Groups in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15625, 14), 390}, // 320 IOPipesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15639, 13), 390}, // 321 IOPipesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10105, 8), 179}, // 322 Image1D in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9664, 11), 150}, // 323 ImageBasic in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10127, 12), 182}, // 324 ImageBuffer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9982, 15), 169}, // 325 ImageCubeArray in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12146, 17), 293}, // 326 ImageFootprintNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11751, 22), 265}, // 327 ImageGatherBiasLodAMD in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9804, 20), 161}, // 328 ImageGatherExtended in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11706, 29), 263}, // 329 ImageGatherExtendedModesQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11684, 22), 262}, // 330 ImageGatherLinearQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10139, 13), 183}, // 331 ImageMSArray in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9690, 12), 152}, // 332 ImageMipmap in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10180, 11), 185}, // 333 ImageQuery in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9675, 15), 151}, // 334 ImageReadWrite in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11789, 21), 268}, // 335 ImageReadWriteLodAMD in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10014, 10), 171}, // 336 ImageRect in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14471, 24), 359}, // 337 IndirectReferencesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10056, 16), 175}, // 338 InputAttachment in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12405, 36), 301}, // 339 InputAttachmentArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12441, 39), 301}, // 340 InputAttachmentArrayDynamicIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12946, 39), 308}, // 341 InputAttachmentArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12985, 42), 308}, // 342 InputAttachmentArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9758, 6), 158}, // 343 Int16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17021, 18), 440}, // 344 Int16AtomicsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11868, 27), 274}, // 345 Int4CooperativeMatrixINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11854, 14), 273}, // 346 Int4TypeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9645, 6), 148}, // 347 Int64 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9651, 13), 149}, // 348 Int64Atomics in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11810, 14), 269}, // 349 Int64ImageEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10051, 5), 174}, // 350 Int8 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14426, 23), 357}, // 351 IntegerFunctions2INTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10209, 22), 187}, // 352 InterpolationFunction in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17364, 17), 454}, // 353 IntrinsicSAMSUNG in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6112, 7), 143}, // 354 Kernel in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15072, 22), 378}, // 355 KernelAttributesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9598, 8), 142}, // 356 Linkage in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9729, 15), 156}, // 357 LiteralSampler in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16059, 20), 407}, // 358 LongCompositesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13856, 14), 338}, // 359 LongVectorEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15224, 15), 382}, // 360 LoopFuseALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15239, 14), 382}, // 361 LoopFuseINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10842, 10), 221}, // 362 MXInt8EXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17155, 25), 446}, // 363 MaskedGatherScatterINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9591, 7), 137}, // 364 Matrix in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15294, 26), 384}, // 365 MemoryAccessAliasingINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6408, 15), 294}, // 366 MeshShadingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6394, 14), 292}, // 367 MeshShadingNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10088, 7), 177}, // 368 MinLod in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7416, 10), 235}, // 369 MultiView in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6496, 14), 192}, // 370 MultiViewport in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11661, 23), 261}, // 371 MultipleWaitQueuesQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10343, 13), 194}, // 372 NamedBarrier in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16079, 11), 408}, // 373 OptNoneEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16090, 13), 408}, // 374 OptNoneINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17091, 11), 443}, // 375 PauseINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8006, 20), 290}, // 376 PerViewAttributesNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6230, 31), 316}, // 377 PhysicalStorageBufferAddresses in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13301, 34), 316}, // 378 PhysicalStorageBufferAddressesEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10356, 12), 195}, // 379 PipeStorage in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9702, 6), 153}, // 380 Pipes in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11987, 16), 281}, // 381 PoisonFreezeKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16971, 18), 438}, // 382 PredicatedIOINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13836, 20), 337}, // 383 PushConstantBanksNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11839, 15), 272}, // 384 QuadControlKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13818, 18), 334}, // 385 RawAccessChainsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9500, 15), 397}, // 386 RayCullMaskKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11438, 12), 249}, // 387 RayQueryKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12018, 44), 284}, // 388 RayQueryMultiLevelAccelerationStructureAMDX in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13751, 25), 330}, // 389 RayQueryPositionFetchKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11415, 23), 248}, // 390 RayQueryProvisionalKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9447, 41), 347}, // 391 RayTracingClusterAccelerationStructureNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9019, 33), 333}, // 392 RayTracingDisplacementMicromapNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6380, 14), 252}, // 393 RayTracingKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9201, 39), 336}, // 394 RayTracingLinearSweptSpheresGeometryNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8905, 23), 313}, // 395 RayTracingMotionBlurNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7843, 46), 283}, // 396 RayTracingMultiLevelAccelerationStructureAMDX in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6367, 13), 312}, // 397 RayTracingNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13651, 29), 326}, // 398 RayTracingOpacityMicromapEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15977, 42), 404}, // 399 RayTracingOpacityMicromapExecutionModeKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13622, 29), 326}, // 400 RayTracingOpacityMicromapKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(8958, 27), 311}, // 401 RayTracingPositionFetchKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13398, 25), 318}, // 402 RayTracingProvisionalKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9162, 28), 335}, // 403 RayTracingSpheresGeometryNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11469, 32), 251}, // 404 RayTraversalPrimitiveCullingKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17199, 20), 448}, // 405 RegisterLimitsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15890, 24), 399}, // 406 ReplicatedCompositesEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14382, 21), 355}, // 407 RoundToInfinityINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17068, 23), 442}, // 408 RoundedDivideSqrtINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11383, 16), 246}, // 409 RoundingModeRTE in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11399, 16), 247}, // 410 RoundingModeRTZ in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15566, 30), 389}, // 411 RuntimeAlignedAttributeALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15596, 29), 389}, // 412 RuntimeAlignedAttributeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12356, 23), 300}, // 413 RuntimeDescriptorArray in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12379, 26), 300}, // 414 RuntimeDescriptorArrayEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12062, 29), 285}, // 415 SampleMaskOverrideCoverageNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11218, 28), 239}, // 416 SampleMaskPostDepthCoverage in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6626, 18), 170}, // 417 SampleRateShading in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10095, 10), 178}, // 418 Sampled1D in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10113, 14), 181}, // 419 SampledBuffer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9997, 17), 180}, // 420 SampledCubeArray in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9882, 33), 164}, // 421 SampledImageArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12719, 36), 305}, // 422 SampledImageArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12755, 39), 305}, // 423 SampledImageArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10024, 12), 172}, // 424 SampledRect in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6270, 7), 138}, // 425 Shader in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13870, 23), 339}, // 426 Shader64BitIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11824, 15), 270}, // 427 ShaderClockKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7739, 18), 271}, // 428 ShaderEnqueueAMDX in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13706, 27), 328}, // 429 ShaderInvocationReorderEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13680, 26), 327}, // 430 ShaderInvocationReorderNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6442, 12), 204}, // 431 ShaderLayer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12319, 17), 299}, // 432 ShaderNonUniform in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12336, 20), 299}, // 433 ShaderNonUniformEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9273, 19), 322}, // 434 ShaderSMBuiltinsNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7945, 19), 289}, // 435 ShaderStereoViewNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6510, 20), 205}, // 436 ShaderViewportIndex in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6454, 28), 287}, // 437 ShaderViewportIndexLayerEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12119, 27), 287}, // 438 ShaderViewportIndexLayerNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7904, 21), 288}, // 439 ShaderViewportMaskNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12246, 14), 297}, // 440 ShadingRateNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11358, 25), 245}, // 441 SignedZeroInfNanPreserve in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10072, 16), 176}, // 442 SparseResidency in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16879, 21), 434}, // 443 SpecConditionalINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16168, 16), 412}, // 444 SplitBarrierEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16184, 18), 412}, // 445 SplitBarrierINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7693, 17), 267}, // 446 StencilExportEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11006, 25), 230}, // 447 StorageBuffer16BitAccess in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11246, 24), 240}, // 448 StorageBuffer8BitAccess in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9915, 34), 165}, // 449 StorageBufferArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12794, 37), 306}, // 450 StorageBufferArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12831, 40), 306}, // 451 StorageBufferArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9949, 33), 166}, // 452 StorageImageArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12871, 36), 307}, // 453 StorageImageArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12907, 39), 307}, // 454 StorageImageArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10152, 28), 184}, // 455 StorageImageExtendedFormats in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9824, 24), 162}, // 456 StorageImageMultisample in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10265, 30), 190}, // 457 StorageImageReadWithoutFormat in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10295, 31), 191}, // 458 StorageImageWriteWithoutFormat in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11133, 21), 233}, // 459 StorageInputOutput16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11111, 22), 232}, // 460 StoragePushConstant16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11304, 21), 242}, // 461 StoragePushConstant8 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10628, 37), 212}, // 462 StorageTensorArrayDynamicIndexingARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10665, 40), 213}, // 463 StorageTensorArrayNonUniformIndexingARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12561, 39), 303}, // 464 StorageTexelBufferArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12600, 42), 303}, // 465 StorageTexelBufferArrayDynamicIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13114, 42), 310}, // 466 StorageTexelBufferArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13156, 45), 310}, // 467 StorageTexelBufferArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11094, 17), 231}, // 468 StorageUniform16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11031, 28), 230}, // 469 StorageUniformBufferBlock16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16698, 23), 428}, // 470 Subgroup2DBlockIOINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16721, 30), 429}, // 471 Subgroup2DBlockTransformINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16751, 30), 430}, // 472 Subgroup2DBlockTransposeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14694, 39), 369}, // 473 SubgroupAvcMotionEstimationChromaINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14623, 33), 367}, // 474 SubgroupAvcMotionEstimationINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14656, 38), 368}, // 475 SubgroupAvcMotionEstimationIntraINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6893, 18), 224}, // 476 SubgroupBallotKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16568, 28), 423}, // 477 SubgroupBitcastShuffleINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14298, 27), 352}, // 478 SubgroupBufferBlockIOINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16648, 28), 426}, // 479 SubgroupBufferPrefetchINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10326, 17), 193}, // 480 SubgroupDispatch in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14325, 26), 353}, // 481 SubgroupImageBlockIOINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14351, 31), 354}, // 482 SubgroupImageMediaBlockIOINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16781, 38), 431}, // 483 SubgroupMatrixMultiplyAccumulateINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14277, 21), 351}, // 484 SubgroupShuffleINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11644, 17), 260}, // 485 SubgroupSizeQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10990, 16), 229}, // 486 SubgroupVoteKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16308, 19), 416}, // 487 TaskSequenceALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16327, 18), 416}, // 488 TaskSequenceINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14226, 19), 349}, // 489 TensorAddressingNV in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17128, 27), 445}, // 490 TensorFloat32RoundingINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10617, 11), 211}, // 491 TensorsARM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16819, 28), 432}, // 492 TernaryBitwiseFunctionINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(6354, 13), 140}, // 493 Tessellation in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9764, 22), 159}, // 494 TessellationPointSize in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11602, 23), 258}, // 495 TextureBlockMatch2QCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11548, 22), 255}, // 496 TextureBlockMatchQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11527, 21), 254}, // 497 TextureBoxFilterQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11501, 26), 253}, // 498 TextureSampleWeightedQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10531, 28), 208}, // 499 TileImageColorReadAccessEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10559, 28), 209}, // 500 TileImageDepthReadAccessEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10587, 30), 210}, // 501 TileImageStencilReadAccessEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(7456, 16), 256}, // 502 TileShadingQCOM in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10231, 18), 188}, // 503 TransformFeedback in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15519, 24), 388}, // 504 USMStorageClassesALTERA in SPV_OPERAND_TYPE_CAPABILITY
  {IR(15543, 23), 388}, // 505 USMStorageClassesINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11059, 35), 231}, // 506 UniformAndStorageBuffer16BitAccess in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11270, 34), 241}, // 507 UniformAndStorageBuffer8BitAccess in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9848, 34), 163}, // 508 UniformBufferArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12642, 37), 304}, // 509 UniformBufferArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12679, 40), 304}, // 510 UniformBufferArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10513, 18), 206}, // 511 UniformDecoration in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12480, 39), 302}, // 512 UniformTexelBufferArrayDynamicIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12519, 42), 302}, // 513 UniformTexelBufferArrayDynamicIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13027, 42), 309}, // 514 UniformTexelBufferArrayNonUniformIndexing in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13069, 45), 309}, // 515 UniformTexelBufferArrayNonUniformIndexingEXT in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14997, 30), 376}, // 516 UnstructuredLoopControlsINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11450, 19), 250}, // 517 UntypedPointersKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(16847, 32), 433}, // 518 UntypedVariableLengthArrayINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14733, 25), 370}, // 519 VariableLengthArrayINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11184, 17), 237}, // 520 VariablePointers in SPV_OPERAND_TYPE_CAPABILITY
  {IR(11154, 30), 236}, // 521 VariablePointersStorageBuffer in SPV_OPERAND_TYPE_CAPABILITY
  {IR(9606, 9), 144}, // 522 Vector16 in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14592, 15), 365}, // 523 VectorAnyINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(14573, 19), 364}, // 524 VectorComputeINTEL in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13201, 18), 314}, // 525 VulkanMemoryModel in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13240, 29), 315}, // 526 VulkanMemoryModelDeviceScope in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13269, 32), 315}, // 527 VulkanMemoryModelDeviceScopeKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(13219, 21), 314}, // 528 VulkanMemoryModelKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(12003, 15), 282}, // 529 WeakLinkageAMD in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10946, 44), 228}, // 530 WorkgroupMemoryExplicitLayout16BitAccessKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10903, 43), 227}, // 531 WorkgroupMemoryExplicitLayout8BitAccessKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(10870, 33), 226}, // 532 WorkgroupMemoryExplicitLayoutKHR in SPV_OPERAND_TYPE_CAPABILITY
  {IR(17393, 8), 456}, // 533 Address in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17401, 8), 457}, // 534 Boolean in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17409, 6), 458}, // 535 Float in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17415, 7), 459}, // 536 Signed in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17422, 11), 460}, // 537 SignedChar in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17433, 9), 461}, // 538 Unsigned in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17442, 13), 462}, // 539 UnsignedChar in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17381, 12), 455}, // 540 Unspecified in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17455, 6), 463}, // 541 Class in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17461, 10), 464}, // 542 Structure in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17471, 6), 465}, // 543 Union in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17492, 20), 467}, // 544 ImportedDeclaration in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY
  {IR(17477, 15), 466}, // 545 ImportedModule in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY
  {IR(17601, 15), 475}, // 546 FlagArtificial in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17616, 13), 476}, // 547 FlagExplicit in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17589, 12), 474}, // 548 FlagFwdDecl in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17679, 21), 480}, // 549 FlagIndirectVariable in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17572, 17), 473}, // 550 FlagIsDefinition in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17756, 16), 484}, // 551 FlagIsEnumClass in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17560, 12), 472}, // 552 FlagIsLocal in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17740, 16), 483}, // 553 FlagIsOptimized in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17533, 14), 470}, // 554 FlagIsPrivate in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17517, 16), 469}, // 555 FlagIsProtected in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17547, 13), 471}, // 556 FlagIsPublic in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17700, 20), 481}, // 557 FlagLValueReference in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17644, 18), 478}, // 558 FlagObjectPointer in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17629, 15), 477}, // 559 FlagPrototyped in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17720, 20), 482}, // 560 FlagRValueReference in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17662, 17), 479}, // 561 FlagStaticMember in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17792, 24), 486}, // 562 FlagTypePassByReference in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17772, 20), 485}, // 563 FlagTypePassByValue in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17512, 5), 468}, // 564 None in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS
  {IR(17877, 9), 491}, // 565 BitPiece in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(17909, 7), 495}, // 566 Constu in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(17816, 6), 487}, // 567 Deref in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(17916, 9), 496}, // 568 Fragment in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(17827, 6), 489}, // 569 Minus in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(17822, 5), 488}, // 570 Plus in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(17866, 11), 490}, // 571 PlusUconst in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(17898, 11), 494}, // 572 StackValue in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(17886, 5), 492}, // 573 Swap in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(17891, 7), 493}, // 574 Xderef in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION
  {IR(17961, 11), 500}, // 575 AtomicType in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(17925, 10), 497}, // 576 ConstType in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(17948, 13), 499}, // 577 RestrictType in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(17935, 13), 498}, // 578 VolatileType in SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(17972, 10), 501}, // 579 Float16NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(17982, 10), 502}, // 580 Float32NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(17992, 10), 503}, // 581 Float64NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18160, 12), 514}, // 582 FloatE4M3NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18172, 12), 515}, // 583 FloatE5M2NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18015, 14), 505}, // 584 SignedInt16NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18029, 14), 506}, // 585 SignedInt32NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18043, 14), 507}, // 586 SignedInt64NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18002, 13), 504}, // 587 SignedInt8NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18120, 19), 512}, // 588 SignedInt8PackedNV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18072, 16), 509}, // 589 UnsignedInt16NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18088, 16), 510}, // 590 UnsignedInt32NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18104, 16), 511}, // 591 UnsignedInt64NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18057, 15), 508}, // 592 UnsignedInt8NV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18139, 21), 513}, // 593 UnsignedInt8PackedNV in SPV_OPERAND_TYPE_COMPONENT_TYPE
  {IR(18236, 28), 519}, // 594 ColumnBlockedInterleavedARM in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {IR(18196, 15), 517}, // 595 ColumnMajorKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {IR(18211, 25), 518}, // 596 RowBlockedInterleavedARM in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {IR(18184, 12), 516}, // 597 RowMajorKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT
  {IR(18272, 27), 521}, // 598 MatrixASignedComponentsKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(18299, 27), 522}, // 599 MatrixBSignedComponentsKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(18326, 27), 523}, // 600 MatrixCSignedComponentsKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(18353, 32), 524}, // 601 MatrixResultSignedComponentsKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(18264, 8), 520}, // 602 NoneKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(18385, 26), 525}, // 603 SaturatingAccumulationKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS
  {IR(18422, 4), 528}, // 604 2x2 in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {IR(18415, 7), 527}, // 605 Column in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {IR(18411, 4), 526}, // 606 Row in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE
  {IR(18426, 11), 529}, // 607 MatrixAKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {IR(18448, 21), 531}, // 608 MatrixAccumulatorKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {IR(18437, 11), 530}, // 609 MatrixBKHR in SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE
  {IR(18480, 14), 533}, // 610 ColumnMajorNV in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(18494, 21), 534}, // 611 InferencingOptimalNV in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(18469, 11), 532}, // 612 RowMajorNV in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(18515, 18), 535}, // 613 TrainingOptimalNV in SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT
  {IR(17393, 8), 537}, // 614 Address in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17401, 8), 538}, // 615 Boolean in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17409, 6), 539}, // 616 Float in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17415, 7), 540}, // 617 Signed in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17422, 11), 541}, // 618 SignedChar in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17433, 9), 542}, // 619 Unsigned in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17442, 13), 543}, // 620 UnsignedChar in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17381, 12), 536}, // 621 Unspecified in SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17455, 6), 544}, // 622 Class in SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {IR(17461, 10), 545}, // 623 Structure in SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {IR(17471, 6), 546}, // 624 Union in SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE
  {IR(17601, 15), 554}, // 625 FlagArtificial in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17616, 13), 555}, // 626 FlagExplicit in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17589, 12), 553}, // 627 FlagFwdDecl in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17679, 21), 559}, // 628 FlagIndirectVariable in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17572, 17), 552}, // 629 FlagIsDefinition in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17560, 12), 551}, // 630 FlagIsLocal in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17740, 16), 562}, // 631 FlagIsOptimized in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17533, 14), 549}, // 632 FlagIsPrivate in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17517, 16), 548}, // 633 FlagIsProtected in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17547, 13), 550}, // 634 FlagIsPublic in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17700, 20), 560}, // 635 FlagLValueReference in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17644, 18), 557}, // 636 FlagObjectPointer in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17629, 15), 556}, // 637 FlagPrototyped in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17720, 20), 561}, // 638 FlagRValueReference in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17662, 17), 558}, // 639 FlagStaticMember in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17512, 5), 547}, // 640 None in SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS
  {IR(17877, 9), 567}, // 641 BitPiece in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(17909, 7), 571}, // 642 Constu in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(17816, 6), 563}, // 643 Deref in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(17827, 6), 565}, // 644 Minus in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(17822, 5), 564}, // 645 Plus in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(17866, 11), 566}, // 646 PlusUconst in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(17898, 11), 570}, // 647 StackValue in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(17886, 5), 568}, // 648 Swap in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(17891, 7), 569}, // 649 Xderef in SPV_OPERAND_TYPE_DEBUG_OPERATION
  {IR(17925, 10), 572}, // 650 ConstType in SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {IR(17948, 13), 574}, // 651 RestrictType in SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {IR(17935, 13), 573}, // 652 VolatileType in SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER
  {IR(21283, 16), 696}, // 653 AliasScopeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18742, 8), 594}, // 654 Aliased in SPV_OPERAND_TYPE_DECORATION
  {IR(19903, 15), 650}, // 655 AliasedPointer in SPV_OPERAND_TYPE_DECORATION
  {IR(19918, 18), 650}, // 656 AliasedPointerEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(19220, 10), 618}, // 657 Alignment in SPV_OPERAND_TYPE_DECORATION
  {IR(19264, 12), 620}, // 658 AlignmentId in SPV_OPERAND_TYPE_DECORATION
  {IR(18593, 12), 581}, // 659 ArrayStride in SPV_OPERAND_TYPE_DECORATION
  {IR(19644, 17), 637}, // 660 ArrayStrideIdEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(20833, 15), 684}, // 661 BankBitsALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20848, 14), 684}, // 662 BankBitsINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20012, 7), 654}, // 663 BankNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20546, 16), 677}, // 664 BankwidthALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20562, 15), 677}, // 665 BankwidthINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18897, 8), 607}, // 666 Binding in SPV_OPERAND_TYPE_DECORATION
  {IR(20037, 16), 656}, // 667 BindlessImageNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20019, 18), 655}, // 668 BindlessSamplerNV in SPV_OPERAND_TYPE_DECORATION
  {IR(18557, 6), 577}, // 669 Block in SPV_OPERAND_TYPE_DECORATION
  {IR(19404, 22), 627}, // 670 BlockMatchSamplerQCOM in SPV_OPERAND_TYPE_DECORATION
  {IR(19382, 22), 626}, // 671 BlockMatchTextureQCOM in SPV_OPERAND_TYPE_DECORATION
  {IR(20068, 13), 658}, // 672 BoundImageNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20053, 15), 657}, // 673 BoundSamplerNV in SPV_OPERAND_TYPE_DECORATION
  {IR(18563, 12), 578}, // 674 BufferBlock in SPV_OPERAND_TYPE_DECORATION
  {IR(21443, 21), 701}, // 675 BufferLocationALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21464, 20), 701}, // 676 BufferLocationINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18674, 8), 586}, // 677 BuiltIn in SPV_OPERAND_TYPE_DECORATION
  {IR(21002, 20), 689}, // 678 BurstCoalesceALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21022, 19), 689}, // 679 BurstCoalesceINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18640, 8), 585}, // 680 CPacked in SPV_OPERAND_TYPE_DECORATION
  {IR(22690, 22), 724}, // 681 CacheControlLoadINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22749, 23), 725}, // 682 CacheControlStoreINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21041, 16), 690}, // 683 CacheSizeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21057, 15), 690}, // 684 CacheSizeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18707, 9), 590}, // 685 Centroid in SPV_OPERAND_TYPE_DECORATION
  {IR(20151, 13), 662}, // 686 ClobberINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18768, 9), 597}, // 687 Coherent in SPV_OPERAND_TYPE_DECORATION
  {IR(18584, 9), 580}, // 688 ColMajor in SPV_OPERAND_TYPE_DECORATION
  {IR(18881, 10), 605}, // 689 Component in SPV_OPERAND_TYPE_DECORATION
  {IR(22637, 17), 723}, // 690 ConditionalINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21866, 28), 711}, // 691 ConduitKernelArgumentALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21894, 27), 711}, // 692 ConduitKernelArgumentINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18759, 9), 596}, // 693 Constant in SPV_OPERAND_TYPE_DECORATION
  {IR(20081, 30), 659}, // 694 CooperativeMatrixTransposeEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(20297, 14), 669}, // 695 CounterBuffer in SPV_OPERAND_TYPE_DECORATION
  {IR(18905, 14), 608}, // 696 DescriptorSet in SPV_OPERAND_TYPE_DECORATION
  {IR(21072, 29), 691}, // 697 DontStaticallyCoalesceALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21101, 28), 691}, // 698 DontStaticallyCoalesceINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20655, 17), 680}, // 699 DoublepumpALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20672, 16), 680}, // 700 DoublepumpINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19426, 18), 628}, // 701 ExplicitInterpAMD in SPV_OPERAND_TYPE_DECORATION
  {IR(19090, 15), 614}, // 702 FPFastMathMode in SPV_OPERAND_TYPE_DECORATION
  {IR(21728, 26), 708}, // 703 FPMaxErrorDecorationINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19040, 15), 613}, // 704 FPRoundingMode in SPV_OPERAND_TYPE_DECORATION
  {IR(18696, 5), 588}, // 705 Flat in SPV_OPERAND_TYPE_DECORATION
  {IR(20862, 21), 685}, // 706 ForcePow2DepthALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20883, 20), 685}, // 707 ForcePow2DepthINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18992, 14), 612}, // 708 FuncParamAttr in SPV_OPERAND_TYPE_DECORATION
  {IR(20208, 21), 665}, // 709 FuncParamIOKindINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20439, 24), 673}, // 710 FunctionDenormModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21557, 31), 703}, // 711 FunctionFloatingPointModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20382, 26), 672}, // 712 FunctionRoundingModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21193, 26), 694}, // 713 FuseLoopsInFunctionALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21219, 25), 694}, // 714 FuseLoopsInFunctionINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18629, 11), 584}, // 715 GLSLPacked in SPV_OPERAND_TYPE_DECORATION
  {IR(18618, 11), 583}, // 716 GLSLShared in SPV_OPERAND_TYPE_DECORATION
  {IR(20271, 26), 668}, // 717 GlobalVariableOffsetINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19981, 31), 653}, // 718 HitObjectShaderRecordBufferEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(19951, 30), 652}, // 719 HitObjectShaderRecordBufferNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20311, 24), 669}, // 720 HlslCounterBufferGOOGLE in SPV_OPERAND_TYPE_DECORATION
  {IR(20348, 19), 670}, // 721 HlslSemanticGOOGLE in SPV_OPERAND_TYPE_DECORATION
  {IR(22488, 16), 720}, // 722 HostAccessINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21484, 20), 702}, // 723 IOPipeStorageALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21504, 19), 702}, // 724 IOPipeStorageINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22580, 29), 722}, // 725 ImplementInRegisterMapALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22609, 28), 722}, // 726 ImplementInRegisterMapINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18891, 6), 606}, // 727 Index in SPV_OPERAND_TYPE_DECORATION
  {IR(22551, 15), 721}, // 728 InitModeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22566, 14), 721}, // 729 InitModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21312, 25), 698}, // 730 InitiationIntervalALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21337, 24), 698}, // 731 InitiationIntervalINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19199, 21), 617}, // 732 InputAttachmentIndex in SPV_OPERAND_TYPE_DECORATION
  {IR(17364, 17), 726}, // 733 IntrinsicSAMSUNG in SPV_OPERAND_TYPE_DECORATION
  {IR(18723, 10), 592}, // 734 Invariant in SPV_OPERAND_TYPE_DECORATION
  {IR(21805, 31), 710}, // 735 LatencyControlConstraintALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21836, 30), 710}, // 736 LatencyControlConstraintINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21754, 26), 709}, // 737 LatencyControlLabelALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21780, 25), 709}, // 738 LatencyControlLabelINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19167, 18), 615}, // 739 LinkageAttributes in SPV_OPERAND_TYPE_DECORATION
  {IR(18872, 9), 604}, // 740 Location in SPV_OPERAND_TYPE_DECORATION
  {IR(21984, 34), 713}, // 741 MMHostInterfaceAddressWidthALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22018, 33), 713}, // 742 MMHostInterfaceAddressWidthINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22051, 31), 714}, // 743 MMHostInterfaceDataWidthALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22082, 30), 714}, // 744 MMHostInterfaceDataWidthINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22112, 29), 715}, // 745 MMHostInterfaceLatencyALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22141, 28), 715}, // 746 MMHostInterfaceLatencyINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22272, 30), 717}, // 747 MMHostInterfaceMaxBurstALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22302, 29), 717}, // 748 MMHostInterfaceMaxBurstINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22203, 35), 716}, // 749 MMHostInterfaceReadWriteModeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22238, 34), 716}, // 750 MMHostInterfaceReadWriteModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(22331, 33), 718}, // 751 MMHostInterfaceWaitRequestALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22364, 32), 718}, // 752 MMHostInterfaceWaitRequestINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21244, 20), 695}, // 753 MathOpDSPModeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21264, 19), 695}, // 754 MathOpDSPModeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18605, 13), 582}, // 755 MatrixStride in SPV_OPERAND_TYPE_DECORATION
  {IR(19230, 14), 619}, // 756 MaxByteOffset in SPV_OPERAND_TYPE_DECORATION
  {IR(19276, 16), 621}, // 757 MaxByteOffsetId in SPV_OPERAND_TYPE_DECORATION
  {IR(21361, 21), 699}, // 758 MaxConcurrencyALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21382, 20), 699}, // 759 MaxConcurrencyINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20577, 23), 678}, // 760 MaxPrivateCopiesALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20600, 22), 678}, // 761 MaxPrivateCopiesINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20688, 20), 681}, // 762 MaxReplicatesALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20708, 19), 681}, // 763 MaxReplicatesINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21648, 18), 706}, // 764 MediaBlockIOINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19936, 15), 651}, // 765 MemberOffsetNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20492, 13), 675}, // 766 MemoryALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20505, 12), 675}, // 767 MemoryINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20768, 12), 683}, // 768 MergeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20780, 11), 683}, // 769 MergeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21299, 13), 697}, // 770 NoAliasINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19185, 14), 616}, // 771 NoContraction in SPV_OPERAND_TYPE_DECORATION
  {IR(18682, 14), 587}, // 772 NoPerspective in SPV_OPERAND_TYPE_DECORATION
  {IR(19336, 13), 623}, // 773 NoSignedWrap in SPV_OPERAND_TYPE_DECORATION
  {IR(19349, 15), 624}, // 774 NoUnsignedWrap in SPV_OPERAND_TYPE_DECORATION
  {IR(19476, 20), 630}, // 775 NodeMaxPayloadsAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(19444, 32), 629}, // 776 NodeSharesPayloadLimitsWithAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(18789, 12), 599}, // 777 NonReadable in SPV_OPERAND_TYPE_DECORATION
  {IR(19843, 11), 648}, // 778 NonUniform in SPV_OPERAND_TYPE_DECORATION
  {IR(19854, 14), 648}, // 779 NonUniformEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(18777, 12), 598}, // 780 NonWritable in SPV_OPERAND_TYPE_DECORATION
  {IR(20517, 15), 676}, // 781 NumbanksALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20532, 14), 676}, // 782 NumbanksINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18919, 7), 609}, // 783 Offset in SPV_OPERAND_TYPE_DECORATION
  {IR(19661, 12), 638}, // 784 OffsetIdEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(19687, 19), 640}, // 785 OverrideCoverageNV in SPV_OPERAND_TYPE_DECORATION
  {IR(19706, 14), 641}, // 786 PassthroughNV in SPV_OPERAND_TYPE_DECORATION
  {IR(18701, 6), 589}, // 787 Patch in SPV_OPERAND_TYPE_DECORATION
  {IR(19616, 28), 636}, // 788 PayloadDispatchIndirectAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(19591, 25), 635}, // 789 PayloadNodeArraySizeAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(19539, 25), 633}, // 790 PayloadNodeBaseIndexAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(19519, 20), 632}, // 791 PayloadNodeNameAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(19564, 27), 634}, // 792 PayloadNodeSparseArrayAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(19767, 16), 644}, // 793 PerPrimitiveEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(19783, 15), 644}, // 794 PerPrimitiveNV in SPV_OPERAND_TYPE_DECORATION
  {IR(19808, 10), 646}, // 795 PerTaskNV in SPV_OPERAND_TYPE_DECORATION
  {IR(19818, 13), 647}, // 796 PerVertexKHR in SPV_OPERAND_TYPE_DECORATION
  {IR(19831, 12), 647}, // 797 PerVertexNV in SPV_OPERAND_TYPE_DECORATION
  {IR(19798, 10), 645}, // 798 PerViewNV in SPV_OPERAND_TYPE_DECORATION
  {IR(21402, 21), 700}, // 799 PipelineEnableALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21423, 20), 700}, // 800 PipelineEnableINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21129, 15), 692}, // 801 PrefetchALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21144, 14), 692}, // 802 PrefetchINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20125, 26), 661}, // 803 ReferencedIndirectlyINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20463, 15), 674}, // 804 RegisterALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20478, 14), 674}, // 805 RegisterINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21921, 32), 712}, // 806 RegisterMapKernelArgumentALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21953, 31), 712}, // 807 RegisterMapKernelArgumentINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18533, 17), 575}, // 808 RelaxedPrecision in SPV_OPERAND_TYPE_DECORATION
  {IR(18733, 9), 593}, // 809 Restrict in SPV_OPERAND_TYPE_DECORATION
  {IR(19868, 16), 649}, // 810 RestrictPointer in SPV_OPERAND_TYPE_DECORATION
  {IR(19884, 19), 649}, // 811 RestrictPointerEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(18575, 9), 579}, // 812 RowMajor in SPV_OPERAND_TYPE_DECORATION
  {IR(20111, 14), 660}, // 813 SIMTCallINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18716, 7), 591}, // 814 Sample in SPV_OPERAND_TYPE_DECORATION
  {IR(18845, 20), 602}, // 815 SaturatedConversion in SPV_OPERAND_TYPE_DECORATION
  {IR(19292, 44), 622}, // 816 SaturatedToLargestFloat8NormalConversionEXT in SPV_OPERAND_TYPE_DECORATION
  {IR(19739, 28), 643}, // 817 SecondaryViewportRelativeNV in SPV_OPERAND_TYPE_DECORATION
  {IR(20164, 17), 663}, // 818 SideEffectsINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20727, 21), 682}, // 819 SimpleDualPortALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20748, 20), 682}, // 820 SimpleDualPortINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21588, 25), 704}, // 821 SingleElementVectorINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20622, 17), 679}, // 822 SinglepumpALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20639, 16), 679}, // 823 SinglepumpINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18550, 7), 576}, // 824 SpecId in SPV_OPERAND_TYPE_DECORATION
  {IR(22396, 27), 719}, // 825 StableKernelArgumentALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(22423, 26), 719}, // 826 StableKernelArgumentINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20256, 15), 667}, // 827 StackCallINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21158, 18), 693}, // 828 StallEnableALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21176, 17), 693}, // 829 StallEnableINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(21666, 16), 707}, // 830 StallFreeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(21682, 15), 707}, // 831 StallFreeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18865, 7), 603}, // 832 Stream in SPV_OPERAND_TYPE_DECORATION
  {IR(20903, 17), 686}, // 833 StridesizeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20920, 16), 686}, // 834 StridesizeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19496, 23), 631}, // 835 TrackFinishWritingAMDX in SPV_OPERAND_TYPE_DECORATION
  {IR(20965, 19), 688}, // 836 TrueDualPortALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20984, 18), 688}, // 837 TrueDualPortINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19673, 14), 639}, // 838 UTFEncodedKHR in SPV_OPERAND_TYPE_DECORATION
  {IR(18801, 8), 600}, // 839 Uniform in SPV_OPERAND_TYPE_DECORATION
  {IR(18835, 10), 601}, // 840 UniformId in SPV_OPERAND_TYPE_DECORATION
  {IR(20335, 13), 670}, // 841 UserSemantic in SPV_OPERAND_TYPE_DECORATION
  {IR(20367, 15), 671}, // 842 UserTypeGOOGLE in SPV_OPERAND_TYPE_DECORATION
  {IR(21613, 35), 705}, // 843 VectorComputeCallableFunctionINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20229, 27), 666}, // 844 VectorComputeFunctionINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(20181, 27), 664}, // 845 VectorComputeVariableINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(19720, 19), 642}, // 846 ViewportRelativeNV in SPV_OPERAND_TYPE_DECORATION
  {IR(18750, 9), 595}, // 847 Volatile in SPV_OPERAND_TYPE_DECORATION
  {IR(19364, 18), 625}, // 848 WeightTextureQCOM in SPV_OPERAND_TYPE_DECORATION
  {IR(20936, 15), 687}, // 849 WordsizeALTERA in SPV_OPERAND_TYPE_DECORATION
  {IR(20951, 14), 687}, // 850 WordsizeINTEL in SPV_OPERAND_TYPE_DECORATION
  {IR(18926, 10), 610}, // 851 XfbBuffer in SPV_OPERAND_TYPE_DECORATION
  {IR(18936, 10), 611}, // 852 XfbStride in SPV_OPERAND_TYPE_DECORATION
  {IR(22772, 3), 727}, // 853 1D in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(22775, 3), 728}, // 854 2D in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(22778, 3), 729}, // 855 3D in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(22791, 7), 732}, // 856 Buffer in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(22781, 5), 730}, // 857 Cube in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(22786, 5), 731}, // 858 Rect in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(22798, 12), 733}, // 859 SubpassData in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(22810, 17), 734}, // 860 TileImageDataEXT in SPV_OPERAND_TYPE_DIMENSIONALITY
  {IR(23970, 20), 804}, // 861 ArithmeticPoisonKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23664, 15), 789}, // 862 CoalescingAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23253, 15), 765}, // 863 ContractionOff in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(11340, 18), 779}, // 864 DenormFlushToZero in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(11325, 15), 778}, // 865 DenormPreserve in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23023, 13), 748}, // 866 DepthGreater in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23036, 10), 749}, // 867 DepthLess in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23008, 15), 747}, // 868 DepthReplacing in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23046, 15), 750}, // 869 DepthUnchanged in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24105, 25), 808}, // 870 DerivativeGroupLinearKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24130, 24), 808}, // 871 DerivativeGroupLinearNV in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24058, 24), 807}, // 872 DerivativeGroupQuadsKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24082, 23), 807}, // 873 DerivativeGroupQuadsNV in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23612, 29), 787}, // 874 EarlyAndLateFragmentTestsAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22975, 19), 744}, // 875 EarlyFragmentTests in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24615, 18), 828}, // 876 FPFastMathDefault in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23280, 10), 767}, // 877 Finalizer in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24430, 26), 820}, // 878 FloatingPointModeALTINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24456, 27), 821}, // 879 FloatingPointModeIEEEINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23268, 12), 766}, // 880 Initializer in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23097, 11), 754}, // 881 InputLines in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23108, 20), 755}, // 882 InputLinesAdjacency in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23085, 12), 753}, // 883 InputPoints in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23138, 24), 757}, // 884 InputTrianglesAdjacency in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22827, 12), 735}, // 885 Invocations in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23679, 15), 790}, // 886 IsApiEntryAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23168, 9), 759}, // 887 Isolines in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23061, 10), 751}, // 888 LocalSize in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23071, 14), 752}, // 889 LocalSizeHint in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23348, 16), 772}, // 890 LocalSizeHintId in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23336, 12), 771}, // 891 LocalSizeId in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23694, 21), 791}, // 892 MaxNodeRecursionAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23739, 21), 794}, // 893 MaxNumWorkgroupsAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24505, 16), 823}, // 894 MaxWorkDimINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24483, 22), 822}, // 895 MaxWorkgroupSizeINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24591, 24), 827}, // 896 MaximallyReconvergesKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24727, 22), 833}, // 897 MaximumRegistersINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24749, 24), 834}, // 898 MaximumRegistersIdINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24704, 23), 832}, // 899 NamedBarrierCountINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24824, 27), 835}, // 900 NamedMaximumRegistersINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24521, 20), 824}, // 901 NoGlobalOffsetINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23364, 34), 773}, // 902 NonCoherentColorAttachmentReadEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23398, 34), 774}, // 903 NonCoherentDepthAttachmentReadEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23432, 36), 775}, // 904 NonCoherentStencilAttachmentReadEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23516, 34), 783}, // 905 NonCoherentTileAttachmentReadQCOM in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24541, 22), 825}, // 906 NumSIMDWorkitemsINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24633, 21), 829}, // 907 OpacityMicromapIdKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22959, 16), 743}, // 908 OriginLowerLeft in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22943, 16), 742}, // 909 OriginUpperLeft in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23205, 16), 762}, // 910 OutputLineStrip in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23990, 15), 805}, // 911 OutputLinesEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24005, 14), 805}, // 912 OutputLinesNV in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23192, 13), 761}, // 913 OutputPoints in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24019, 20), 806}, // 914 OutputPrimitivesEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24039, 19), 806}, // 915 OutputPrimitivesNV in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23221, 20), 763}, // 916 OutputTriangleStrip in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24154, 19), 809}, // 917 OutputTrianglesEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24173, 18), 809}, // 918 OutputTrianglesNV in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23177, 15), 760}, // 919 OutputVertices in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22924, 19), 741}, // 920 PixelCenterInteger in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24191, 25), 810}, // 921 PixelInterlockOrderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24216, 27), 811}, // 922 PixelInterlockUnorderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22994, 10), 745}, // 923 PointMode in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23498, 18), 777}, // 924 PostDepthCoverage in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23911, 19), 801}, // 925 QuadDerivativesKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23162, 6), 758}, // 926 Quads in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24678, 26), 831}, // 927 RegisterMapInterfaceINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23930, 20), 802}, // 928 RequireFullQuadsKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(11383, 16), 781}, // 929 RoundingModeRTE in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24409, 21), 819}, // 930 RoundingModeRTNINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24388, 21), 818}, // 931 RoundingModeRTPINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(11399, 16), 782}, // 932 RoundingModeRTZ in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24243, 26), 812}, // 933 SampleInterlockOrderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24269, 28), 813}, // 934 SampleInterlockUnorderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24563, 28), 826}, // 935 SchedulerTargetFmaxMhzINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(13870, 23), 816}, // 936 Shader64BitIndexingEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(7757, 16), 793}, // 937 ShaderIndexAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24297, 31), 814}, // 938 ShadingRateInterlockOrderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24328, 33), 815}, // 939 ShadingRateInterlockUnorderedEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24361, 27), 817}, // 940 SharedLocalMemorySizeINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23950, 20), 803}, // 941 SharesInputWithAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(11358, 25), 780}, // 942 SignedZeroInfNanPreserve in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22839, 13), 736}, // 943 SpacingEqual in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22852, 22), 737}, // 944 SpacingFractionalEven in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22874, 21), 738}, // 945 SpacingFractionalOdd in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23715, 24), 792}, // 946 StaticNumWorkgroupsAMDX in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23864, 25), 799}, // 947 StencilRefGreaterBackAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23788, 26), 796}, // 948 StencilRefGreaterFrontAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23889, 22), 800}, // 949 StencilRefLessBackAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23814, 23), 797}, // 950 StencilRefLessFrontAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23641, 23), 788}, // 951 StencilRefReplacingEXT in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23837, 27), 798}, // 952 StencilRefUnchangedBackAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23760, 28), 795}, // 953 StencilRefUnchangedFrontAMD in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24654, 24), 830}, // 954 StreamingInterfaceINTEL in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(6864, 13), 768}, // 955 SubgroupSize in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23591, 21), 786}, // 956 SubgroupSizeFullQCOM in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23570, 21), 785}, // 957 SubgroupSizeHalfQCOM in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23468, 30), 776}, // 958 SubgroupUniformControlFlowKHR in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23290, 22), 769}, // 959 SubgroupsPerWorkgroup in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23312, 24), 770}, // 960 SubgroupsPerWorkgroupId in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23550, 20), 784}, // 961 TileShadingRateQCOM in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23128, 10), 756}, // 962 Triangles in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23241, 12), 764}, // 963 VecTypeHint in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22909, 15), 740}, // 964 VertexOrderCcw in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(22895, 14), 739}, // 965 VertexOrderCw in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(23004, 4), 746}, // 966 Xfb in SPV_OPERAND_TYPE_EXECUTION_MODE
  {IR(24989, 10), 847}, // 967 AnyHitKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24999, 9), 847}, // 968 AnyHitNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25050, 12), 850}, // 969 CallableKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25062, 11), 850}, // 970 CallableNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25008, 14), 848}, // 971 ClosestHitKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25022, 13), 848}, // 972 ClosestHitNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(17916, 9), 840}, // 973 Fragment in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24901, 10), 841}, // 974 GLCompute in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(6345, 9), 839}, // 975 Geometry in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24958, 16), 846}, // 976 IntersectionKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24974, 15), 846}, // 977 IntersectionNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(6112, 7), 842}, // 978 Kernel in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25081, 8), 852}, // 979 MeshEXT in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24918, 7), 844}, // 980 MeshNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25035, 8), 849}, // 981 MissKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25043, 7), 849}, // 982 MissNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24925, 17), 845}, // 983 RayGenerationKHR in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24942, 16), 845}, // 984 RayGenerationNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25073, 8), 851}, // 985 TaskEXT in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24911, 7), 843}, // 986 TaskNV in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24858, 20), 837}, // 987 TessellationControl in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24878, 23), 838}, // 988 TessellationEvaluation in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(24851, 7), 836}, // 989 Vertex in SPV_OPERAND_TYPE_EXECUTION_MODEL
  {IR(25098, 12), 854}, // 990 FlushToZero in SPV_OPERAND_TYPE_FPDENORM_MODE
  {IR(25089, 9), 853}, // 991 Preserve in SPV_OPERAND_TYPE_FPDENORM_MODE
  {IR(25110, 12), 855}, // 992 BFloat16KHR in SPV_OPERAND_TYPE_FPENCODING
  {IR(25178, 14), 860}, // 993 Float4E2M1EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(25150, 14), 858}, // 994 Float6E2M3EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(25164, 14), 859}, // 995 Float6E3M2EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(25122, 14), 856}, // 996 Float8E4M3EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(25136, 14), 857}, // 997 Float8E5M2EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(10820, 22), 861}, // 998 Float8UnsignedE8M0EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(10842, 10), 862}, // 999 MXInt8EXT in SPV_OPERAND_TYPE_FPENCODING
  {IR(25197, 4), 864}, // 1000 ALT in SPV_OPERAND_TYPE_FPOPERATION_MODE
  {IR(25192, 5), 863}, // 1001 IEEE in SPV_OPERAND_TYPE_FPOPERATION_MODE
  {IR(25235, 14), 871}, // 1002 AllowContract in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25249, 23), 871}, // 1003 AllowContractFastINTEL in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25272, 13), 872}, // 1004 AllowReassoc in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25285, 18), 872}, // 1005 AllowReassocINTEL in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25219, 11), 869}, // 1006 AllowRecip in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25303, 15), 873}, // 1007 AllowTransform in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25230, 5), 870}, // 1008 Fast in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25215, 4), 868}, // 1009 NSZ in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(17512, 5), 865}, // 1010 None in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25208, 7), 867}, // 1011 NotInf in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25201, 7), 866}, // 1012 NotNaN in SPV_OPERAND_TYPE_FP_FAST_MATH_MODE
  {IR(25318, 4), 874}, // 1013 RTE in SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {IR(25330, 4), 877}, // 1014 RTN in SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {IR(25326, 4), 876}, // 1015 RTP in SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {IR(25322, 4), 875}, // 1016 RTZ in SPV_OPERAND_TYPE_FP_ROUNDING_MODE
  {IR(25366, 18), 880}, // 1017 Horizontal2Pixels in SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {IR(25384, 18), 881}, // 1018 Horizontal4Pixels in SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {IR(25334, 16), 878}, // 1019 Vertical2Pixels in SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {IR(25350, 16), 879}, // 1020 Vertical4Pixels in SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE
  {IR(25425, 6), 886}, // 1021 Const in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(25409, 11), 884}, // 1022 DontInline in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(25402, 7), 883}, // 1023 Inline in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(17512, 5), 882}, // 1024 None in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(16079, 11), 887}, // 1025 OptNoneEXT in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(16090, 13), 887}, // 1026 OptNoneINTEL in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(25420, 5), 885}, // 1027 Pure in SPV_OPERAND_TYPE_FUNCTION_CONTROL
  {IR(25441, 6), 890}, // 1028 ByVal in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(25452, 8), 892}, // 1029 NoAlias in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(25460, 10), 893}, // 1030 NoCapture in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(25478, 12), 895}, // 1031 NoReadWrite in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(25470, 8), 894}, // 1032 NoWrite in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(25490, 21), 896}, // 1033 RuntimeAlignedALTERA in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(25511, 20), 896}, // 1034 RuntimeAlignedINTEL in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(25436, 5), 889}, // 1035 Sext in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(25447, 5), 891}, // 1036 Sret in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(25431, 5), 888}, // 1037 Zext in SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE
  {IR(25531, 14), 897}, // 1038 Gather4x1QCOM in SPV_OPERAND_TYPE_GATHER_MODES
  {IR(25545, 12), 898}, // 1039 GatherDQCOM in SPV_OPERAND_TYPE_GATHER_MODES
  {IR(25557, 13), 899}, // 1040 GatherH2QCOM in SPV_OPERAND_TYPE_GATHER_MODES
  {IR(25570, 13), 900}, // 1041 GatherV2QCOM in SPV_OPERAND_TYPE_GATHER_MODES
  {IR(25618, 16), 904}, // 1042 ClusteredReduce in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(25604, 14), 903}, // 1043 ExclusiveScan in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(25590, 14), 902}, // 1044 InclusiveScan in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(25730, 28), 907}, // 1045 PartitionedExclusiveScanEXT in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(25758, 27), 907}, // 1046 PartitionedExclusiveScanNV in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(25675, 28), 906}, // 1047 PartitionedInclusiveScanEXT in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(25703, 27), 906}, // 1048 PartitionedInclusiveScanNV in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(25634, 21), 905}, // 1049 PartitionedReduceEXT in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(25655, 20), 905}, // 1050 PartitionedReduceNV in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(25583, 7), 901}, // 1051 Reduce in SPV_OPERAND_TYPE_GROUP_OPERATION
  {IR(25785, 10), 908}, // 1052 NoneINTEL in SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {IR(25795, 10), 909}, // 1053 ReadINTEL in SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {IR(25816, 15), 911}, // 1054 ReadWriteINTEL in SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {IR(25805, 11), 910}, // 1055 WriteINTEL in SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER
  {IR(25831, 5), 913}, // 1056 Bias in SPV_OPERAND_TYPE_IMAGE
  {IR(25845, 12), 916}, // 1057 ConstOffset in SPV_OPERAND_TYPE_IMAGE
  {IR(25857, 13), 918}, // 1058 ConstOffsets in SPV_OPERAND_TYPE_IMAGE
  {IR(25840, 5), 915}, // 1059 Grad in SPV_OPERAND_TYPE_IMAGE
  {IR(25836, 4), 914}, // 1060 Lod in SPV_OPERAND_TYPE_IMAGE
  {IR(25870, 19), 921}, // 1061 MakeTexelAvailable in SPV_OPERAND_TYPE_IMAGE
  {IR(25889, 22), 921}, // 1062 MakeTexelAvailableKHR in SPV_OPERAND_TYPE_IMAGE
  {IR(25911, 17), 922}, // 1063 MakeTexelVisible in SPV_OPERAND_TYPE_IMAGE
  {IR(25928, 20), 922}, // 1064 MakeTexelVisibleKHR in SPV_OPERAND_TYPE_IMAGE
  {IR(10088, 7), 920}, // 1065 MinLod in SPV_OPERAND_TYPE_IMAGE
  {IR(25948, 16), 923}, // 1066 NonPrivateTexel in SPV_OPERAND_TYPE_IMAGE
  {IR(25964, 19), 923}, // 1067 NonPrivateTexelKHR in SPV_OPERAND_TYPE_IMAGE
  {IR(17512, 5), 912}, // 1068 None in SPV_OPERAND_TYPE_IMAGE
  {IR(26036, 12), 927}, // 1069 Nontemporal in SPV_OPERAND_TYPE_IMAGE
  {IR(18919, 7), 917}, // 1070 Offset in SPV_OPERAND_TYPE_IMAGE
  {IR(26048, 8), 928}, // 1071 Offsets in SPV_OPERAND_TYPE_IMAGE
  {IR(18716, 7), 919}, // 1072 Sample in SPV_OPERAND_TYPE_IMAGE
  {IR(26014, 11), 925}, // 1073 SignExtend in SPV_OPERAND_TYPE_IMAGE
  {IR(25983, 14), 924}, // 1074 VolatileTexel in SPV_OPERAND_TYPE_IMAGE
  {IR(25997, 17), 924}, // 1075 VolatileTexelKHR in SPV_OPERAND_TYPE_IMAGE
  {IR(26025, 11), 926}, // 1076 ZeroExtend in SPV_OPERAND_TYPE_IMAGE
  {IR(17409, 6), 943}, // 1077 Float in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26217, 10), 942}, // 1078 HalfFloat in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26152, 12), 937}, // 1079 SignedInt16 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26164, 12), 938}, // 1080 SignedInt32 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26141, 11), 936}, // 1081 SignedInt8 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26066, 11), 930}, // 1082 SnormInt16 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26056, 10), 929}, // 1083 SnormInt8 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26126, 15), 935}, // 1084 UnormInt101010 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26238, 17), 945}, // 1085 UnormInt101010_2 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26255, 16), 946}, // 1086 UnormInt10X6EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26388, 16), 953}, // 1087 UnormInt12X4EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26404, 16), 954}, // 1088 UnormInt14X2EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26087, 11), 932}, // 1089 UnormInt16 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26227, 11), 944}, // 1090 UnormInt24 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26311, 20), 949}, // 1091 UnormInt2_101010EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26077, 10), 931}, // 1092 UnormInt8 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26112, 14), 934}, // 1093 UnormShort555 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26098, 14), 933}, // 1094 UnormShort565 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26331, 19), 950}, // 1095 UnsignedInt10X6EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26350, 19), 951}, // 1096 UnsignedInt12X4EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26369, 19), 952}, // 1097 UnsignedInt14X2EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26189, 14), 940}, // 1098 UnsignedInt16 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26203, 14), 941}, // 1099 UnsignedInt32 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26176, 13), 939}, // 1100 UnsignedInt8 in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26271, 20), 947}, // 1101 UnsignedIntRaw10EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26291, 20), 948}, // 1102 UnsignedIntRaw12EXT in SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE
  {IR(26422, 2), 956}, // 1103 A in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26523, 5), 974}, // 1104 ABGR in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26444, 5), 962}, // 1105 ARGB in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26439, 5), 961}, // 1106 BGRA in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26481, 6), 968}, // 1107 Depth in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26487, 13), 969}, // 1108 DepthStencil in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26449, 10), 963}, // 1109 Intensity in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26459, 10), 964}, // 1110 Luminance in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26420, 2), 955}, // 1111 R in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26427, 3), 958}, // 1112 RA in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26424, 3), 957}, // 1113 RG in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26430, 4), 959}, // 1114 RGB in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26434, 5), 960}, // 1115 RGBA in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26476, 5), 967}, // 1116 RGBx in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26472, 4), 966}, // 1117 RGx in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26469, 3), 965}, // 1118 Rx in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26517, 6), 973}, // 1119 sBGRA in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26500, 5), 970}, // 1120 sRGB in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26511, 6), 972}, // 1121 sRGBA in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26505, 6), 971}, // 1122 sRGBx in SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER
  {IR(26528, 28), 975}, // 1123 InitOnDeviceReprogramALTERA in SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {IR(26556, 27), 975}, // 1124 InitOnDeviceReprogramINTEL in SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {IR(26583, 24), 976}, // 1125 InitOnDeviceResetALTERA in SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {IR(26607, 23), 976}, // 1126 InitOnDeviceResetINTEL in SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER
  {IR(26630, 7), 977}, // 1127 NoWait in SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {IR(26637, 11), 978}, // 1128 WaitKernel in SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {IR(26648, 14), 979}, // 1129 WaitWorkGroup in SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS
  {IR(26662, 12), 981}, // 1130 CmdExecTime in SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO
  {IR(17512, 5), 980}, // 1131 None in SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO
  {IR(26674, 13), 983}, // 1132 MayUsePrintf in SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS
  {IR(17512, 5), 982}, // 1133 None in SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS
  {IR(26687, 7), 984}, // 1134 Export in SPV_OPERAND_TYPE_LINKAGE_TYPE
  {IR(26694, 7), 985}, // 1135 Import in SPV_OPERAND_TYPE_LINKAGE_TYPE
  {IR(26701, 12), 986}, // 1136 LinkOnceODR in SPV_OPERAND_TYPE_LINKAGE_TYPE
  {IR(26713, 8), 987}, // 1137 WeakAMD in SPV_OPERAND_TYPE_LINKAGE_TYPE
  {IR(26735, 12), 989}, // 1138 CachedINTEL in SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {IR(26787, 17), 992}, // 1139 ConstCachedINTEL in SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {IR(26762, 25), 991}, // 1140 InvalidateAfterReadINTEL in SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {IR(26747, 15), 990}, // 1141 StreamingINTEL in SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {IR(26721, 14), 988}, // 1142 UncachedINTEL in SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL
  {IR(26927, 22), 1005}, // 1143 DependencyArrayALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26949, 21), 1005}, // 1144 DependencyArrayINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26822, 19), 996}, // 1145 DependencyInfinite in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26841, 17), 997}, // 1146 DependencyLength in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26811, 11), 995}, // 1147 DontUnroll in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(21312, 25), 1003}, // 1148 InitiationIntervalALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(21337, 24), 1003}, // 1149 InitiationIntervalINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26886, 18), 1000}, // 1150 IterationMultiple in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26970, 19), 1007}, // 1151 LoopCoalesceALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26989, 18), 1007}, // 1152 LoopCoalesceINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27132, 16), 1011}, // 1153 LoopCountALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27148, 15), 1011}, // 1154 LoopCountINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(21361, 21), 1004}, // 1155 MaxConcurrencyALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(21382, 20), 1004}, // 1156 MaxConcurrencyINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27007, 22), 1008}, // 1157 MaxInterleavingALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27029, 21), 1008}, // 1158 MaxInterleavingINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26872, 14), 999}, // 1159 MaxIterations in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27163, 27), 1012}, // 1160 MaxReinvocationDelayALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27190, 26), 1012}, // 1161 MaxReinvocationDelayINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26858, 14), 998}, // 1162 MinIterations in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(11661, 23), 1013}, // 1163 MultipleWaitQueuesQCOM in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27103, 15), 1010}, // 1164 NoFusionALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27118, 14), 1010}, // 1165 NoFusionINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(17512, 5), 993}, // 1166 None in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26914, 13), 1002}, // 1167 PartialCount in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26904, 10), 1001}, // 1168 PeelCount in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(21402, 21), 1006}, // 1169 PipelineEnableALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(21423, 20), 1006}, // 1170 PipelineEnableINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27050, 27), 1009}, // 1171 SpeculatedIterationsALTERA in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27077, 26), 1009}, // 1172 SpeculatedIterationsINTEL in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(26804, 7), 994}, // 1173 Unroll in SPV_OPERAND_TYPE_LOOP_CONTROL
  {IR(27499, 27), 1027}, // 1174 MatrixAPackedBFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27447, 26), 1025}, // 1175 MatrixAPackedFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27367, 23), 1021}, // 1176 MatrixAPackedInt4INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27321, 23), 1019}, // 1177 MatrixAPackedInt8INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27216, 29), 1015}, // 1178 MatrixASignedComponentsINTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27413, 17), 1023}, // 1179 MatrixATF32INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27526, 27), 1028}, // 1180 MatrixBPackedBFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27473, 26), 1026}, // 1181 MatrixBPackedFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27390, 23), 1022}, // 1182 MatrixBPackedInt4INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27344, 23), 1020}, // 1183 MatrixBPackedInt8INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27245, 29), 1016}, // 1184 MatrixBSignedComponentsINTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27430, 17), 1024}, // 1185 MatrixBTF32INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27274, 21), 1017}, // 1186 MatrixCBFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27295, 26), 1018}, // 1187 MatrixResultBFloat16INTEL in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(17512, 5), 1014}, // 1188 None in SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS
  {IR(27686, 20), 1036}, // 1189 AliasScopeINTELMask in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(27553, 8), 1031}, // 1190 Aligned in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(27561, 21), 1033}, // 1191 MakePointerAvailable in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(27582, 24), 1033}, // 1192 MakePointerAvailableKHR in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(27606, 19), 1034}, // 1193 MakePointerVisible in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(27625, 22), 1034}, // 1194 MakePointerVisibleKHR in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(27706, 17), 1037}, // 1195 NoAliasINTELMask in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(27647, 18), 1035}, // 1196 NonPrivatePointer in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(27665, 21), 1035}, // 1197 NonPrivatePointerKHR in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(17512, 5), 1029}, // 1198 None in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(26036, 12), 1032}, // 1199 Nontemporal in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(18750, 9), 1030}, // 1200 Volatile in SPV_OPERAND_TYPE_MEMORY_ACCESS
  {IR(27730, 8), 1039}, // 1201 GLSL450 in SPV_OPERAND_TYPE_MEMORY_MODEL
  {IR(27738, 7), 1040}, // 1202 OpenCL in SPV_OPERAND_TYPE_MEMORY_MODEL
  {IR(27723, 7), 1038}, // 1203 Simple in SPV_OPERAND_TYPE_MEMORY_MODEL
  {IR(27745, 7), 1041}, // 1204 Vulkan in SPV_OPERAND_TYPE_MEMORY_MODEL
  {IR(27752, 10), 1041}, // 1205 VulkanKHR in SPV_OPERAND_TYPE_MEMORY_MODEL
  {IR(27770, 8), 1043}, // 1206 Acquire in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27786, 15), 1045}, // 1207 AcquireRelease in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27890, 20), 1051}, // 1208 AtomicCounterMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27869, 21), 1050}, // 1209 CrossWorkgroupMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27910, 12), 1052}, // 1210 ImageMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27951, 14), 1054}, // 1211 MakeAvailable in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27965, 17), 1054}, // 1212 MakeAvailableKHR in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27982, 12), 1055}, // 1213 MakeVisible in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27994, 15), 1055}, // 1214 MakeVisibleKHR in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(17512, 5), 1042}, // 1215 None in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27922, 13), 1053}, // 1216 OutputMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27935, 16), 1053}, // 1217 OutputMemoryKHR in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27762, 8), 1042}, // 1218 Relaxed in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27778, 8), 1044}, // 1219 Release in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27801, 23), 1046}, // 1220 SequentiallyConsistent in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27838, 15), 1048}, // 1221 SubgroupMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27824, 14), 1047}, // 1222 UniformMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(18750, 9), 1056}, // 1223 Volatile in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(27853, 16), 1049}, // 1224 WorkgroupMemory in SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID
  {IR(28009, 10), 1057}, // 1225 AutoINTEL in SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS
  {IR(28024, 4), 1059}, // 1226 SAT in SPV_OPERAND_TYPE_OVERFLOW_MODES
  {IR(28037, 8), 1061}, // 1227 SAT_SYM in SPV_OPERAND_TYPE_OVERFLOW_MODES
  {IR(28028, 9), 1060}, // 1228 SAT_ZERO in SPV_OPERAND_TYPE_OVERFLOW_MODES
  {IR(28019, 5), 1058}, // 1229 WRAP in SPV_OPERAND_TYPE_OVERFLOW_MODES
  {IR(28045, 25), 1062}, // 1230 PackedVectorFormat4x8Bit in SPV_OPERAND_TYPE_PACKED_VECTOR_FORMAT
  {IR(28070, 28), 1062}, // 1231 PackedVectorFormat4x8BitKHR in SPV_OPERAND_TYPE_PACKED_VECTOR_FORMAT
  {IR(28111, 4), 1065}, // 1232 RND in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28144, 9), 1069}, // 1233 RND_CONV in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28153, 13), 1070}, // 1234 RND_CONV_ODD in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28124, 8), 1067}, // 1235 RND_INF in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28132, 12), 1068}, // 1236 RND_MIN_INF in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28115, 9), 1066}, // 1237 RND_ZERO in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28098, 4), 1063}, // 1238 TRN in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(28102, 9), 1064}, // 1239 TRN_ZERO in SPV_OPERAND_TYPE_QUANTIZATION_MODES
  {IR(17512, 5), 1071}, // 1240 None in SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {IR(28166, 25), 1072}, // 1241 RobustnessPerComponentNV in SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {IR(28191, 23), 1073}, // 1242 RobustnessPerElementNV in SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS
  {IR(28283, 27), 1079}, // 1243 CullBackFacingTrianglesKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28310, 28), 1080}, // 1244 CullFrontFacingTrianglesKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28352, 16), 1082}, // 1245 CullNoOpaqueKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28338, 14), 1081}, // 1246 CullOpaqueKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28452, 30), 1085}, // 1247 ForceOpacityMicromap2StateEXT in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28422, 30), 1085}, // 1248 ForceOpacityMicromap2StateKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28224, 12), 1076}, // 1249 NoOpaqueKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(18264, 8), 1074}, // 1250 NoneKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28214, 10), 1075}, // 1251 OpaqueKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28409, 13), 1084}, // 1252 SkipAABBsKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28385, 24), 1083}, // 1253 SkipBuiltinPrimitivesNV in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28259, 24), 1078}, // 1254 SkipClosestHitShaderKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28368, 17), 1083}, // 1255 SkipTrianglesKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28236, 23), 1077}, // 1256 TerminateOnFirstHitKHR in SPV_OPERAND_TYPE_RAY_FLAGS
  {IR(28523, 37), 1087}, // 1257 RayQueryCandidateIntersectionAABBKHR in SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE
  {IR(28482, 41), 1086}, // 1258 RayQueryCandidateIntersectionTriangleKHR in SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE
  {IR(28638, 42), 1090}, // 1259 RayQueryCommittedIntersectionGeneratedKHR in SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {IR(28560, 37), 1088}, // 1260 RayQueryCommittedIntersectionNoneKHR in SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {IR(28597, 41), 1089}, // 1261 RayQueryCommittedIntersectionTriangleKHR in SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE
  {IR(28680, 33), 1091}, // 1262 RayQueryCandidateIntersectionKHR in SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION
  {IR(28713, 33), 1092}, // 1263 RayQueryCommittedIntersectionKHR in SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION
  {IR(28758, 6), 1095}, // 1264 Clamp in SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {IR(28746, 12), 1094}, // 1265 ClampToEdge in SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {IR(17512, 5), 1093}, // 1266 None in SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {IR(28764, 7), 1096}, // 1267 Repeat in SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {IR(28771, 15), 1097}, // 1268 RepeatMirrored in SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE
  {IR(28794, 7), 1099}, // 1269 Linear in SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE
  {IR(28786, 8), 1098}, // 1270 Nearest in SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE
  {IR(28859, 13), 1108}, // 1271 R11fG11fB10f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28901, 4), 1114}, // 1272 R16 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28939, 9), 1119}, // 1273 R16Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28872, 5), 1109}, // 1274 R16f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29001, 5), 1128}, // 1275 R16i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29072, 6), 1138}, // 1276 R16ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28825, 5), 1103}, // 1277 R32f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28979, 5), 1124}, // 1278 R32i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29036, 6), 1133}, // 1279 R32ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29089, 5), 1141}, // 1280 R64i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29083, 6), 1140}, // 1281 R64ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28905, 3), 1115}, // 1282 R8 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28948, 8), 1120}, // 1283 R8Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29006, 4), 1129}, // 1284 R8i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29078, 5), 1139}, // 1285 R8ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28892, 5), 1112}, // 1286 Rg16 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28920, 10), 1117}, // 1287 Rg16Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28853, 6), 1107}, // 1288 Rg16f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28990, 6), 1126}, // 1289 Rg16i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29059, 7), 1136}, // 1290 Rg16ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28847, 6), 1106}, // 1291 Rg32f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28984, 6), 1125}, // 1292 Rg32i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29052, 7), 1135}, // 1293 Rg32ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28897, 4), 1113}, // 1294 Rg8 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28930, 9), 1118}, // 1295 Rg8Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28996, 5), 1127}, // 1296 Rg8i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29066, 6), 1137}, // 1297 Rg8ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28884, 8), 1111}, // 1298 Rgb10A2 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29042, 10), 1134}, // 1299 Rgb10a2ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28877, 7), 1110}, // 1300 Rgba16 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28908, 12), 1116}, // 1301 Rgba16Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28817, 8), 1102}, // 1302 Rgba16f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28964, 8), 1122}, // 1303 Rgba16i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29019, 9), 1131}, // 1304 Rgba16ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28809, 8), 1101}, // 1305 Rgba32f in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28956, 8), 1121}, // 1306 Rgba32i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29010, 9), 1130}, // 1307 Rgba32ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28830, 6), 1104}, // 1308 Rgba8 in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28836, 11), 1105}, // 1309 Rgba8Snorm in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28972, 7), 1123}, // 1310 Rgba8i in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29028, 8), 1132}, // 1311 Rgba8ui in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(28801, 8), 1100}, // 1312 Unknown in SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT
  {IR(29094, 12), 1142}, // 1313 CrossDevice in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(29106, 7), 1143}, // 1314 Device in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(29132, 11), 1146}, // 1315 Invocation in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(29143, 12), 1147}, // 1316 QueueFamily in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(29155, 15), 1147}, // 1317 QueueFamilyKHR in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(29170, 14), 1148}, // 1318 ShaderCallKHR in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(29123, 9), 1145}, // 1319 Subgroup in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(29113, 10), 1144}, // 1320 Workgroup in SPV_OPERAND_TYPE_SCOPE_ID
  {IR(29192, 12), 1151}, // 1321 DontFlatten in SPV_OPERAND_TYPE_SELECTION_CONTROL
  {IR(29184, 8), 1150}, // 1322 Flatten in SPV_OPERAND_TYPE_SELECTION_CONTROL
  {IR(17512, 5), 1149}, // 1323 None in SPV_OPERAND_TYPE_SELECTION_CONTROL
  {IR(29204, 29), 1152}, // 1324 IdentifierPossibleDuplicates in SPV_OPERAND_TYPE_SHDEBUG100_BUILD_IDENTIFIER_FLAGS
  {IR(17393, 8), 1154}, // 1325 Address in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17401, 8), 1155}, // 1326 Boolean in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17409, 6), 1156}, // 1327 Float in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17415, 7), 1157}, // 1328 Signed in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17422, 11), 1158}, // 1329 SignedChar in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17433, 9), 1159}, // 1330 Unsigned in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17442, 13), 1160}, // 1331 UnsignedChar in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17381, 12), 1153}, // 1332 Unspecified in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING
  {IR(17455, 6), 1161}, // 1333 Class in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17461, 10), 1162}, // 1334 Structure in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17471, 6), 1163}, // 1335 Union in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE
  {IR(17492, 20), 1165}, // 1336 ImportedDeclaration in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY
  {IR(17477, 15), 1164}, // 1337 ImportedModule in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY
  {IR(17601, 15), 1173}, // 1338 FlagArtificial in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17616, 13), 1174}, // 1339 FlagExplicit in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17589, 12), 1172}, // 1340 FlagFwdDecl in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17679, 21), 1178}, // 1341 FlagIndirectVariable in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17572, 17), 1171}, // 1342 FlagIsDefinition in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17756, 16), 1182}, // 1343 FlagIsEnumClass in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17560, 12), 1170}, // 1344 FlagIsLocal in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17740, 16), 1181}, // 1345 FlagIsOptimized in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17533, 14), 1168}, // 1346 FlagIsPrivate in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17517, 16), 1167}, // 1347 FlagIsProtected in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17547, 13), 1169}, // 1348 FlagIsPublic in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17700, 20), 1179}, // 1349 FlagLValueReference in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17644, 18), 1176}, // 1350 FlagObjectPointer in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17629, 15), 1175}, // 1351 FlagPrototyped in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17720, 20), 1180}, // 1352 FlagRValueReference in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17662, 17), 1177}, // 1353 FlagStaticMember in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17792, 24), 1184}, // 1354 FlagTypePassByReference in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17772, 20), 1183}, // 1355 FlagTypePassByValue in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(29233, 26), 1185}, // 1356 FlagUnknownPhysicalLayout in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17512, 5), 1166}, // 1357 None in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS
  {IR(17877, 9), 1190}, // 1358 BitPiece in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(17909, 7), 1194}, // 1359 Constu in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(17816, 6), 1186}, // 1360 Deref in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(17916, 9), 1195}, // 1361 Fragment in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(17827, 6), 1188}, // 1362 Minus in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(17822, 5), 1187}, // 1363 Plus in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(17866, 11), 1189}, // 1364 PlusUconst in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(17898, 11), 1193}, // 1365 StackValue in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(17886, 5), 1191}, // 1366 Swap in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(17891, 7), 1192}, // 1367 Xderef in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION
  {IR(17961, 11), 1199}, // 1368 AtomicType in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(17925, 10), 1196}, // 1369 ConstType in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(17948, 13), 1198}, // 1370 RestrictType in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(17935, 13), 1197}, // 1371 VolatileType in SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER
  {IR(29351, 9), 1215}, // 1372 ApilaJai in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29294, 15), 1206}, // 1373 CPP_for_OpenCL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29259, 5), 1201}, // 1374 ESSL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29264, 5), 1202}, // 1375 GLSL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29314, 7), 1208}, // 1376 HERO_C in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29289, 5), 1205}, // 1377 HLSL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29321, 5), 1209}, // 1378 NZSL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29269, 9), 1203}, // 1379 OpenCL_C in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29278, 11), 1204}, // 1380 OpenCL_CPP in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29346, 5), 1214}, // 1381 Pred in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29341, 5), 1213}, // 1382 Rust in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29309, 5), 1207}, // 1383 SYCL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29331, 6), 1211}, // 1384 Slang in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(28801, 8), 1200}, // 1385 Unknown in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29326, 5), 1210}, // 1386 WGSL in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29337, 4), 1212}, // 1387 Zig in SPV_OPERAND_TYPE_SOURCE_LANGUAGE
  {IR(29442, 14), 1226}, // 1388 AtomicCounter in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29524, 16), 1232}, // 1389 CallableDataKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29540, 15), 1232}, // 1390 CallableDataNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29860, 17), 1242}, // 1391 CodeSectionINTEL in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29389, 15), 1221}, // 1392 CrossWorkgroup in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29877, 17), 1243}, // 1393 DeviceOnlyALTERA in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29894, 16), 1243}, // 1394 DeviceOnlyINTEL in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29412, 9), 1223}, // 1395 Function in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29421, 8), 1224}, // 1396 Generic in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29629, 16), 1235}, // 1397 HitAttributeKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29645, 15), 1235}, // 1398 HitAttributeNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29838, 22), 1241}, // 1399 HitObjectAttributeEXT in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29793, 21), 1239}, // 1400 HitObjectAttributeNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29910, 15), 1244}, // 1401 HostOnlyALTERA in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29925, 14), 1244}, // 1402 HostOnlyINTEL in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29456, 6), 1227}, // 1403 Image in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29555, 24), 1233}, // 1404 IncomingCallableDataKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29579, 23), 1233}, // 1405 IncomingCallableDataNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29660, 22), 1236}, // 1406 IncomingRayPayloadKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29682, 21), 1236}, // 1407 IncomingRayPayloadNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29376, 6), 1217}, // 1408 Input in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29508, 16), 1231}, // 1409 NodePayloadAMDX in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29382, 7), 1219}, // 1410 Output in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29746, 22), 1238}, // 1411 PhysicalStorageBuffer in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29768, 25), 1238}, // 1412 PhysicalStorageBufferEXT in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29404, 8), 1222}, // 1413 Private in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29429, 13), 1225}, // 1414 PushConstant in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29602, 14), 1234}, // 1415 RayPayloadKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29616, 13), 1234}, // 1416 RayPayloadNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29703, 22), 1237}, // 1417 ShaderRecordBufferKHR in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29725, 21), 1237}, // 1418 ShaderRecordBufferNV in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29462, 14), 1228}, // 1419 StorageBuffer in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29814, 24), 1240}, // 1420 TaskPayloadWorkgroupEXT in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29489, 19), 1230}, // 1421 TileAttachmentQCOM in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29476, 13), 1229}, // 1422 TileImageEXT in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(18801, 8), 1218}, // 1423 Uniform in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29360, 16), 1216}, // 1424 UniformConstant in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(29113, 10), 1220}, // 1425 Workgroup in SPV_OPERAND_TYPE_STORAGE_CLASS
  {IR(26747, 15), 1248}, // 1426 StreamingINTEL in SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {IR(26721, 14), 1245}, // 1427 UncachedINTEL in SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {IR(29957, 15), 1247}, // 1428 WriteBackINTEL in SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {IR(29939, 18), 1246}, // 1429 WriteThroughINTEL in SPV_OPERAND_TYPE_STORE_CACHE_CONTROL
  {IR(29983, 11), 1251}, // 1430 DecodeFunc in SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {IR(29994, 17), 1252}, // 1431 DecodeVectorFunc in SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {IR(17512, 5), 1249}, // 1432 None in SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {IR(29972, 11), 1250}, // 1433 TensorView in SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS
  {IR(28746, 12), 1255}, // 1434 ClampToEdge in SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {IR(18759, 9), 1254}, // 1435 Constant in SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {IR(28764, 7), 1256}, // 1436 Repeat in SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {IR(28771, 15), 1257}, // 1437 RepeatMirrored in SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {IR(30011, 10), 1253}, // 1438 Undefined in SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE
  {IR(30064, 24), 1261}, // 1439 MakeElementAvailableARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {IR(30088, 22), 1262}, // 1440 MakeElementVisibleARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {IR(30110, 21), 1263}, // 1441 NonPrivateElementARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {IR(30021, 8), 1258}, // 1442 NoneARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {IR(30029, 15), 1259}, // 1443 NontemporalARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
  {IR(30044, 20), 1260}, // 1444 OutOfBoundsValueARM in SPV_OPERAND_TYPE_TENSOR_OPERANDS
}};

IndexRange OperandNameRangeForKind(spv_operand_type_t type) {
  switch(type) {
    case SPV_OPERAND_TYPE_ACCESS_QUALIFIER: return IR(0, 3);
    case SPV_OPERAND_TYPE_ADDRESSING_MODEL: return IR(3, 5);
    case SPV_OPERAND_TYPE_BUILT_IN: return IR(8, 153);
    case SPV_OPERAND_TYPE_CAPABILITY: return IR(161, 372);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(533, 8);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE: return IR(541, 3);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY: return IR(544, 2);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS: return IR(546, 19);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION: return IR(565, 10);
    case SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER: return IR(575, 4);
    case SPV_OPERAND_TYPE_COMPONENT_TYPE: return IR(579, 15);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_LAYOUT: return IR(594, 4);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_OPERANDS: return IR(598, 6);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE: return IR(604, 3);
    case SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_USE: return IR(607, 3);
    case SPV_OPERAND_TYPE_COOPERATIVE_VECTOR_MATRIX_LAYOUT: return IR(610, 4);
    case SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(614, 8);
    case SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE: return IR(622, 3);
    case SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS: return IR(625, 16);
    case SPV_OPERAND_TYPE_DEBUG_OPERATION: return IR(641, 9);
    case SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER: return IR(650, 3);
    case SPV_OPERAND_TYPE_DECORATION: return IR(653, 200);
    case SPV_OPERAND_TYPE_DIMENSIONALITY: return IR(853, 8);
    case SPV_OPERAND_TYPE_EXECUTION_MODE: return IR(861, 106);
    case SPV_OPERAND_TYPE_EXECUTION_MODEL: return IR(967, 23);
    case SPV_OPERAND_TYPE_FPDENORM_MODE: return IR(990, 2);
    case SPV_OPERAND_TYPE_FPENCODING: return IR(992, 8);
    case SPV_OPERAND_TYPE_FPOPERATION_MODE: return IR(1000, 2);
    case SPV_OPERAND_TYPE_FP_FAST_MATH_MODE: return IR(1002, 11);
    case SPV_OPERAND_TYPE_FP_ROUNDING_MODE: return IR(1013, 4);
    case SPV_OPERAND_TYPE_FRAGMENT_SHADING_RATE: return IR(1017, 4);
    case SPV_OPERAND_TYPE_FUNCTION_CONTROL: return IR(1021, 7);
    case SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE: return IR(1028, 10);
    case SPV_OPERAND_TYPE_GATHER_MODES: return IR(1038, 4);
    case SPV_OPERAND_TYPE_GROUP_OPERATION: return IR(1042, 10);
    case SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER: return IR(1052, 4);
    case SPV_OPERAND_TYPE_IMAGE: return IR(1056, 21);
    case SPV_OPERAND_TYPE_IMAGE_CHANNEL_DATA_TYPE: return IR(1077, 26);
    case SPV_OPERAND_TYPE_IMAGE_CHANNEL_ORDER: return IR(1103, 20);
    case SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER: return IR(1123, 4);
    case SPV_OPERAND_TYPE_KERNEL_ENQ_FLAGS: return IR(1127, 3);
    case SPV_OPERAND_TYPE_KERNEL_PROFILING_INFO: return IR(1130, 2);
    case SPV_OPERAND_TYPE_KERNEL_PROPERTY_FLAGS: return IR(1132, 2);
    case SPV_OPERAND_TYPE_LINKAGE_TYPE: return IR(1134, 4);
    case SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL: return IR(1138, 5);
    case SPV_OPERAND_TYPE_LOOP_CONTROL: return IR(1143, 31);
    case SPV_OPERAND_TYPE_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS: return IR(1174, 15);
    case SPV_OPERAND_TYPE_MEMORY_ACCESS: return IR(1189, 12);
    case SPV_OPERAND_TYPE_MEMORY_MODEL: return IR(1201, 5);
    case SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID: return IR(1206, 19);
    case SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS: return IR(1225, 1);
    case SPV_OPERAND_TYPE_OVERFLOW_MODES: return IR(1226, 4);
    case SPV_OPERAND_TYPE_PACKED_VECTOR_FORMAT: return IR(1230, 2);
    case SPV_OPERAND_TYPE_QUANTIZATION_MODES: return IR(1232, 8);
    case SPV_OPERAND_TYPE_RAW_ACCESS_CHAIN_OPERANDS: return IR(1240, 3);
    case SPV_OPERAND_TYPE_RAY_FLAGS: return IR(1243, 14);
    case SPV_OPERAND_TYPE_RAY_QUERY_CANDIDATE_INTERSECTION_TYPE: return IR(1257, 2);
    case SPV_OPERAND_TYPE_RAY_QUERY_COMMITTED_INTERSECTION_TYPE: return IR(1259, 3);
    case SPV_OPERAND_TYPE_RAY_QUERY_INTERSECTION: return IR(1262, 2);
    case SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE: return IR(1264, 5);
    case SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE: return IR(1269, 2);
    case SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT: return IR(1271, 42);
    case SPV_OPERAND_TYPE_SCOPE_ID: return IR(1313, 8);
    case SPV_OPERAND_TYPE_SELECTION_CONTROL: return IR(1321, 3);
    case SPV_OPERAND_TYPE_SHDEBUG100_BUILD_IDENTIFIER_FLAGS: return IR(1324, 1);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING: return IR(1325, 8);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_COMPOSITE_TYPE: return IR(1333, 3);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_IMPORTED_ENTITY: return IR(1336, 2);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS: return IR(1338, 20);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_OPERATION: return IR(1358, 10);
    case SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_TYPE_QUALIFIER: return IR(1368, 4);
    case SPV_OPERAND_TYPE_SOURCE_LANGUAGE: return IR(1372, 16);
    case SPV_OPERAND_TYPE_STORAGE_CLASS: return IR(1388, 38);
    case SPV_OPERAND_TYPE_STORE_CACHE_CONTROL: return IR(1426, 4);
    case SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS: return IR(1430, 4);
    case SPV_OPERAND_TYPE_TENSOR_CLAMP_MODE: return IR(1434, 5);
    case SPV_OPERAND_TYPE_TENSOR_OPERANDS: return IR(1439, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_IMAGE: return IR(1056, 21);
    case SPV_OPERAND_TYPE_OPTIONAL_ACCESS_QUALIFIER: return IR(0, 3);
    case SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS: return IR(1189, 12);
    case SPV_OPERAND_TYPE_OPTIONAL_PACKED_VECTOR_FORMAT: return IR(1230, 2);
    case SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS: return IR(598, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS: return IR(1174, 15);
    case SPV_OPERAND_TYPE_OPTIONAL_RAW_ACCESS_CHAIN_OPERANDS: return IR(1240, 3);
    case SPV_OPERAND_TYPE_OPTIONAL_FPENCODING: return IR(992, 8);
    case SPV_OPERAND_TYPE_OPTIONAL_TENSOR_OPERANDS: return IR(1439, 6);
    case SPV_OPERAND_TYPE_OPTIONAL_CAPABILITY: return IR(161, 372);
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
static const std::array<InstructionDesc, 891> kInstructionDesc{{
  {spv::Op::OpNop, false, false, IR(0, 0), IR(30131, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpUndef, true, true, IR(39, 2), IR(30187, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpSourceContinued, false, false, IR(11, 1), IR(30193, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpSource, false, false, IR(41, 4), IR(30312, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpSourceExtension, false, false, IR(11, 1), IR(30319, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpName, false, false, IR(45, 2), IR(30335, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpMemberName, false, false, IR(47, 3), IR(30340, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpString, true, false, IR(50, 2), IR(30351, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpLine, false, false, IR(52, 3), IR(30358, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpExtension, false, false, IR(11, 1), IR(30363, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kExtension},
  {spv::Op::OpExtInstImport, true, false, IR(50, 2), IR(30373, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kExtension},
  {spv::Op::OpExtInst, true, true, IR(55, 4), IR(30433, 8), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kExtension},
  {spv::Op::OpMemoryModel, false, false, IR(59, 2), IR(30505, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpEntryPoint, false, false, IR(61, 4), IR(30579, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpExecutionMode, false, false, IR(65, 2), IR(30622, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpCapability, false, false, IR(67, 1), IR(30664, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpTypeVoid, true, false, IR(68, 1), IR(30675, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeBool, true, false, IR(68, 1), IR(30684, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeInt, true, false, IR(69, 3), IR(30693, 8), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeFloat, true, false, IR(72, 3), IR(30738, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeVector, true, false, IR(75, 3), IR(30748, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeMatrix, true, false, IR(75, 3), IR(30759, 11), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeImage, true, false, IR(78, 9), IR(30883, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeSampler, true, false, IR(68, 1), IR(30893, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeSampledImage, true, false, IR(87, 2), IR(30905, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeArray, true, false, IR(89, 3), IR(30922, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeRuntimeArray, true, false, IR(87, 2), IR(30932, 17), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeStruct, true, false, IR(92, 2), IR(30949, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeOpaque, true, false, IR(50, 2), IR(30960, 11), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypePointer, true, false, IR(94, 3), IR(31002, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeFunction, true, false, IR(97, 3), IR(31014, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeEvent, true, false, IR(68, 1), IR(31027, 10), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeDeviceEvent, true, false, IR(68, 1), IR(31037, 16), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeReserveId, true, false, IR(68, 1), IR(31053, 14), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeQueue, true, false, IR(68, 1), IR(31067, 10), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypePipe, true, false, IR(100, 2), IR(31077, 9), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeForwardPointer, false, false, IR(102, 2), IR(31086, 19), IR(0, 0), IR(226, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpConstantTrue, true, true, IR(39, 2), IR(31105, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstantFalse, true, true, IR(39, 2), IR(31118, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstant, true, true, IR(104, 3), IR(18759, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstantComposite, true, true, IR(107, 3), IR(31170, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstantSampler, true, true, IR(110, 5), IR(31266, 16), IR(0, 0), IR(228, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstantNull, true, true, IR(39, 2), IR(31282, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantTrue, true, true, IR(39, 2), IR(31295, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantFalse, true, true, IR(39, 2), IR(31312, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstant, true, true, IR(104, 3), IR(31330, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantComposite, true, true, IR(107, 3), IR(31343, 22), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantOp, true, true, IR(115, 3), IR(31406, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpFunction, true, true, IR(118, 4), IR(29412, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpFunctionParameter, true, true, IR(39, 2), IR(31455, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpFunctionEnd, false, false, IR(0, 0), IR(31473, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpFunctionCall, true, true, IR(122, 4), IR(31485, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpVariable, true, true, IR(126, 4), IR(31498, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpImageTexelPointer, true, true, IR(130, 5), IR(31507, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpLoad, true, true, IR(135, 4), IR(31565, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpStore, false, false, IR(139, 3), IR(31570, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCopyMemory, false, false, IR(142, 4), IR(31576, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCopyMemorySized, false, false, IR(146, 5), IR(31587, 16), IR(0, 0), IR(229, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpAccessChain, true, true, IR(122, 4), IR(31603, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpInBoundsAccessChain, true, true, IR(122, 4), IR(31615, 20), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpPtrAccessChain, true, true, IR(151, 5), IR(31635, 15), IR(0, 0), IR(231, 4), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpArrayLength, true, true, IR(156, 4), IR(31650, 12), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpGenericPtrMemSemantics, true, true, IR(160, 3), IR(31662, 23), IR(0, 0), IR(220, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpInBoundsPtrAccessChain, true, true, IR(151, 5), IR(31685, 23), IR(0, 0), IR(1, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpDecorate, false, false, IR(163, 2), IR(31736, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpMemberDecorate, false, false, IR(165, 3), IR(31745, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpDecorationGroup, true, false, IR(68, 1), IR(31760, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpGroupDecorate, false, false, IR(168, 2), IR(31776, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpGroupMemberDecorate, false, false, IR(170, 2), IR(31835, 20), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpVectorExtractDynamic, true, true, IR(172, 4), IR(31855, 21), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpVectorInsertDynamic, true, true, IR(130, 5), IR(31876, 20), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpVectorShuffle, true, true, IR(176, 5), IR(31896, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpCompositeConstruct, true, true, IR(107, 3), IR(31910, 19), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpCompositeExtract, true, true, IR(181, 4), IR(31929, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpCompositeInsert, true, true, IR(176, 5), IR(31946, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpCopyObject, true, true, IR(160, 3), IR(31962, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpTranspose, true, true, IR(160, 3), IR(31973, 10), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpSampledImage, true, true, IR(172, 4), IR(31983, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleImplicitLod, true, true, IR(185, 5), IR(32028, 23), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleExplicitLod, true, true, IR(190, 5), IR(32074, 23), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleDrefImplicitLod, true, true, IR(195, 6), IR(32097, 27), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleDrefExplicitLod, true, true, IR(201, 6), IR(32124, 27), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleProjImplicitLod, true, true, IR(185, 5), IR(32151, 27), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleProjExplicitLod, true, true, IR(190, 5), IR(32178, 27), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleProjDrefImplicitLod, true, true, IR(195, 6), IR(32205, 31), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSampleProjDrefExplicitLod, true, true, IR(201, 6), IR(32236, 31), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageFetch, true, true, IR(185, 5), IR(32267, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageGather, true, true, IR(195, 6), IR(32278, 12), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageDrefGather, true, true, IR(195, 6), IR(32290, 16), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageRead, true, true, IR(185, 5), IR(32306, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageWrite, false, false, IR(207, 4), IR(32316, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImage, true, true, IR(160, 3), IR(29456, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQueryFormat, true, true, IR(160, 3), IR(32327, 17), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQueryOrder, true, true, IR(160, 3), IR(32344, 16), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQuerySizeLod, true, true, IR(172, 4), IR(32360, 18), IR(0, 0), IR(235, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQuerySize, true, true, IR(160, 3), IR(32378, 15), IR(0, 0), IR(235, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQueryLod, true, true, IR(172, 4), IR(32393, 14), IR(0, 0), IR(237, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQueryLevels, true, true, IR(160, 3), IR(32407, 17), IR(0, 0), IR(235, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageQuerySamples, true, true, IR(160, 3), IR(32424, 18), IR(0, 0), IR(235, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpConvertFToU, true, true, IR(160, 3), IR(32442, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertFToS, true, true, IR(160, 3), IR(32454, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertSToF, true, true, IR(160, 3), IR(32466, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertUToF, true, true, IR(160, 3), IR(32478, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpUConvert, true, true, IR(160, 3), IR(32490, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpSConvert, true, true, IR(160, 3), IR(32499, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpFConvert, true, true, IR(160, 3), IR(32508, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpQuantizeToF16, true, true, IR(160, 3), IR(32517, 14), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertPtrToU, true, true, IR(160, 3), IR(32531, 14), IR(0, 0), IR(226, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpSatConvertSToU, true, true, IR(160, 3), IR(32545, 15), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpSatConvertUToS, true, true, IR(160, 3), IR(32560, 15), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertUToPtr, true, true, IR(160, 3), IR(32575, 14), IR(0, 0), IR(226, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpPtrCastToGeneric, true, true, IR(160, 3), IR(32589, 17), IR(0, 0), IR(220, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpGenericCastToPtr, true, true, IR(160, 3), IR(32606, 17), IR(0, 0), IR(220, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpGenericCastToPtrExplicit, true, true, IR(211, 4), IR(32623, 25), IR(0, 0), IR(220, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpBitcast, true, true, IR(160, 3), IR(32648, 8), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpSNegate, true, true, IR(160, 3), IR(32656, 8), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFNegate, true, true, IR(160, 3), IR(32664, 8), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpIAdd, true, true, IR(172, 4), IR(32672, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFAdd, true, true, IR(172, 4), IR(32677, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpISub, true, true, IR(172, 4), IR(32682, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFSub, true, true, IR(172, 4), IR(32687, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpIMul, true, true, IR(172, 4), IR(32692, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFMul, true, true, IR(172, 4), IR(32697, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpUDiv, true, true, IR(172, 4), IR(32702, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSDiv, true, true, IR(172, 4), IR(32707, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFDiv, true, true, IR(172, 4), IR(32712, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpUMod, true, true, IR(172, 4), IR(32717, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSRem, true, true, IR(172, 4), IR(32722, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSMod, true, true, IR(172, 4), IR(32727, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFRem, true, true, IR(172, 4), IR(32732, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpFMod, true, true, IR(172, 4), IR(32737, 5), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpVectorTimesScalar, true, true, IR(172, 4), IR(32742, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpMatrixTimesScalar, true, true, IR(172, 4), IR(32760, 18), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpVectorTimesMatrix, true, true, IR(172, 4), IR(32778, 18), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpMatrixTimesVector, true, true, IR(172, 4), IR(32796, 18), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpMatrixTimesMatrix, true, true, IR(172, 4), IR(32814, 18), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpOuterProduct, true, true, IR(172, 4), IR(32832, 13), IR(0, 0), IR(69, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpDot, true, true, IR(172, 4), IR(32845, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpIAddCarry, true, true, IR(172, 4), IR(32849, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpISubBorrow, true, true, IR(172, 4), IR(32859, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpUMulExtended, true, true, IR(172, 4), IR(32870, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSMulExtended, true, true, IR(172, 4), IR(32883, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpAny, true, true, IR(160, 3), IR(32896, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpAll, true, true, IR(160, 3), IR(32900, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpIsNan, true, true, IR(160, 3), IR(32904, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpIsInf, true, true, IR(160, 3), IR(32910, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpIsFinite, true, true, IR(160, 3), IR(32916, 9), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpIsNormal, true, true, IR(160, 3), IR(32925, 9), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSignBitSet, true, true, IR(160, 3), IR(32934, 11), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLessOrGreater, true, true, IR(172, 4), IR(32945, 14), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), SPV_SPIRV_VERSION_WORD(1,5), PrintingClass::kRelational_and_Logical},
  {spv::Op::OpOrdered, true, true, IR(172, 4), IR(32959, 8), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpUnordered, true, true, IR(172, 4), IR(32967, 10), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLogicalEqual, true, true, IR(172, 4), IR(32977, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLogicalNotEqual, true, true, IR(172, 4), IR(32990, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLogicalOr, true, true, IR(172, 4), IR(33006, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLogicalAnd, true, true, IR(172, 4), IR(33016, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpLogicalNot, true, true, IR(160, 3), IR(33027, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSelect, true, true, IR(130, 5), IR(33038, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpIEqual, true, true, IR(172, 4), IR(33045, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpINotEqual, true, true, IR(172, 4), IR(33052, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpUGreaterThan, true, true, IR(172, 4), IR(33062, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSGreaterThan, true, true, IR(172, 4), IR(33075, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpUGreaterThanEqual, true, true, IR(172, 4), IR(33088, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSGreaterThanEqual, true, true, IR(172, 4), IR(33106, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpULessThan, true, true, IR(172, 4), IR(33124, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSLessThan, true, true, IR(172, 4), IR(33134, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpULessThanEqual, true, true, IR(172, 4), IR(33144, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpSLessThanEqual, true, true, IR(172, 4), IR(33159, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdEqual, true, true, IR(172, 4), IR(33174, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordEqual, true, true, IR(172, 4), IR(33184, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdNotEqual, true, true, IR(172, 4), IR(33196, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordNotEqual, true, true, IR(172, 4), IR(33209, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdLessThan, true, true, IR(172, 4), IR(33224, 13), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordLessThan, true, true, IR(172, 4), IR(33237, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdGreaterThan, true, true, IR(172, 4), IR(33252, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordGreaterThan, true, true, IR(172, 4), IR(33268, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdLessThanEqual, true, true, IR(172, 4), IR(33286, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordLessThanEqual, true, true, IR(172, 4), IR(33304, 20), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFOrdGreaterThanEqual, true, true, IR(172, 4), IR(33324, 21), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpFUnordGreaterThanEqual, true, true, IR(172, 4), IR(33345, 23), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kRelational_and_Logical},
  {spv::Op::OpShiftRightLogical, true, true, IR(172, 4), IR(33368, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpShiftRightArithmetic, true, true, IR(172, 4), IR(33386, 21), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpShiftLeftLogical, true, true, IR(172, 4), IR(33407, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitwiseOr, true, true, IR(172, 4), IR(33424, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitwiseXor, true, true, IR(172, 4), IR(33434, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitwiseAnd, true, true, IR(172, 4), IR(33445, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpNot, true, true, IR(160, 3), IR(33456, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitFieldInsert, true, true, IR(215, 6), IR(33460, 15), IR(0, 0), IR(238, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitFieldSExtract, true, true, IR(130, 5), IR(33475, 17), IR(0, 0), IR(238, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitFieldUExtract, true, true, IR(130, 5), IR(33492, 17), IR(0, 0), IR(238, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitReverse, true, true, IR(160, 3), IR(33509, 11), IR(0, 0), IR(238, 2), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpBitCount, true, true, IR(160, 3), IR(33520, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpDPdx, true, true, IR(160, 3), IR(33529, 5), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpDPdy, true, true, IR(160, 3), IR(33534, 5), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpFwidth, true, true, IR(160, 3), IR(33539, 7), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpDPdxFine, true, true, IR(160, 3), IR(33546, 9), IR(0, 0), IR(240, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpDPdyFine, true, true, IR(160, 3), IR(33555, 9), IR(0, 0), IR(240, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpFwidthFine, true, true, IR(160, 3), IR(33564, 11), IR(0, 0), IR(240, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpDPdxCoarse, true, true, IR(160, 3), IR(33575, 11), IR(0, 0), IR(240, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpDPdyCoarse, true, true, IR(160, 3), IR(33586, 11), IR(0, 0), IR(240, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpFwidthCoarse, true, true, IR(160, 3), IR(33597, 13), IR(0, 0), IR(240, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDerivative},
  {spv::Op::OpEmitVertex, false, false, IR(0, 0), IR(33610, 11), IR(0, 0), IR(72, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPrimitive},
  {spv::Op::OpEndPrimitive, false, false, IR(0, 0), IR(33621, 13), IR(0, 0), IR(72, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPrimitive},
  {spv::Op::OpEmitStreamVertex, false, false, IR(10, 1), IR(33634, 17), IR(0, 0), IR(128, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPrimitive},
  {spv::Op::OpEndStreamPrimitive, false, false, IR(10, 1), IR(33651, 19), IR(0, 0), IR(128, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPrimitive},
  {spv::Op::OpControlBarrier, false, false, IR(221, 3), IR(33707, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpMemoryBarrier, false, false, IR(224, 2), IR(33722, 14), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpAtomicLoad, true, true, IR(226, 5), IR(33736, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicStore, false, false, IR(231, 4), IR(33747, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicExchange, true, true, IR(235, 6), IR(33759, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicCompareExchange, true, true, IR(241, 8), IR(33774, 22), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicCompareExchangeWeak, true, true, IR(241, 8), IR(33796, 26), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), SPV_SPIRV_VERSION_WORD(1,3), PrintingClass::kAtomic},
  {spv::Op::OpAtomicIIncrement, true, true, IR(226, 5), IR(33822, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicIDecrement, true, true, IR(226, 5), IR(33839, 17), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicIAdd, true, true, IR(235, 6), IR(33856, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicISub, true, true, IR(235, 6), IR(33867, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicSMin, true, true, IR(235, 6), IR(33878, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicUMin, true, true, IR(235, 6), IR(33889, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicSMax, true, true, IR(235, 6), IR(33900, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicUMax, true, true, IR(235, 6), IR(33911, 11), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicAnd, true, true, IR(235, 6), IR(33922, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicOr, true, true, IR(235, 6), IR(33932, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicXor, true, true, IR(235, 6), IR(33941, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpPhi, true, true, IR(107, 3), IR(33951, 4), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpLoopMerge, false, false, IR(249, 3), IR(33985, 10), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpSelectionMerge, false, false, IR(252, 2), IR(34030, 15), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpLabel, true, false, IR(68, 1), IR(34045, 6), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpBranch, false, false, IR(10, 1), IR(34051, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpBranchConditional, false, false, IR(254, 4), IR(34058, 18), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpSwitch, false, false, IR(258, 3), IR(34121, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpKill, false, false, IR(0, 0), IR(34128, 5), IR(0, 0), IR(3, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpReturn, false, false, IR(0, 0), IR(34133, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpReturnValue, false, false, IR(10, 1), IR(34140, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpUnreachable, false, false, IR(0, 0), IR(34152, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpLifetimeStart, false, false, IR(261, 2), IR(34164, 14), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpLifetimeStop, false, false, IR(261, 2), IR(34178, 13), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpGroupAsyncCopy, true, true, IR(263, 8), IR(34191, 15), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupWaitEvents, false, false, IR(271, 3), IR(34206, 16), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupAll, true, true, IR(274, 4), IR(34222, 9), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupAny, true, true, IR(274, 4), IR(34231, 9), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupBroadcast, true, true, IR(278, 5), IR(34240, 15), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupIAdd, true, true, IR(283, 5), IR(34288, 10), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFAdd, true, true, IR(283, 5), IR(34298, 10), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFMin, true, true, IR(283, 5), IR(34308, 10), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupUMin, true, true, IR(283, 5), IR(34318, 10), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupSMin, true, true, IR(283, 5), IR(34328, 10), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFMax, true, true, IR(283, 5), IR(34338, 10), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupUMax, true, true, IR(283, 5), IR(34348, 10), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupSMax, true, true, IR(283, 5), IR(34358, 10), IR(0, 0), IR(241, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpReadPipe, true, true, IR(215, 6), IR(34368, 9), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpWritePipe, true, true, IR(215, 6), IR(34377, 10), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpReservedReadPipe, true, true, IR(288, 8), IR(34387, 17), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpReservedWritePipe, true, true, IR(288, 8), IR(34404, 18), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpReserveReadPipePackets, true, true, IR(215, 6), IR(34422, 23), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpReserveWritePipePackets, true, true, IR(215, 6), IR(34445, 24), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpCommitReadPipe, false, false, IR(296, 4), IR(34469, 15), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpCommitWritePipe, false, false, IR(296, 4), IR(34484, 16), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpIsValidReserveId, true, true, IR(160, 3), IR(34500, 17), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGetNumPipePackets, true, true, IR(130, 5), IR(34517, 18), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGetMaxPipePackets, true, true, IR(130, 5), IR(34535, 18), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGroupReserveReadPipePackets, true, true, IR(300, 7), IR(34553, 28), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGroupReserveWritePipePackets, true, true, IR(300, 7), IR(34581, 29), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGroupCommitReadPipe, false, false, IR(307, 5), IR(34610, 20), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGroupCommitWritePipe, false, false, IR(307, 5), IR(34630, 21), IR(0, 0), IR(78, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpEnqueueMarker, true, true, IR(215, 6), IR(34651, 14), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpEnqueueKernel, true, true, IR(312, 13), IR(34665, 14), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetKernelNDrangeSubGroupCount, true, true, IR(325, 7), IR(34679, 30), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetKernelNDrangeMaxSubGroupSize, true, true, IR(325, 7), IR(34709, 32), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetKernelWorkGroupSize, true, true, IR(215, 6), IR(34741, 23), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetKernelPreferredWorkGroupSizeMultiple, true, true, IR(215, 6), IR(34764, 40), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpRetainEvent, false, false, IR(10, 1), IR(34804, 12), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpReleaseEvent, false, false, IR(10, 1), IR(34816, 13), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpCreateUserEvent, true, true, IR(39, 2), IR(34829, 16), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpIsValidEvent, true, true, IR(160, 3), IR(34845, 13), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpSetUserEventStatus, false, false, IR(36, 2), IR(34858, 19), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpCaptureEventProfilingInfo, false, false, IR(33, 3), IR(34877, 26), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetDefaultQueue, true, true, IR(39, 2), IR(34903, 16), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpBuildNDRange, true, true, IR(130, 5), IR(34919, 13), IR(0, 0), IR(77, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpImageSparseSampleImplicitLod, true, true, IR(185, 5), IR(34932, 29), IR(0, 0), IR(242, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleExplicitLod, true, true, IR(190, 5), IR(34961, 29), IR(0, 0), IR(242, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleDrefImplicitLod, true, true, IR(195, 6), IR(34990, 33), IR(0, 0), IR(242, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleDrefExplicitLod, true, true, IR(201, 6), IR(35023, 33), IR(0, 0), IR(242, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleProjImplicitLod, true, true, IR(185, 5), IR(35056, 33), IR(0, 0), IR(242, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleProjExplicitLod, true, true, IR(190, 5), IR(35089, 33), IR(0, 0), IR(242, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleProjDrefImplicitLod, true, true, IR(195, 6), IR(35122, 37), IR(0, 0), IR(242, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseSampleProjDrefExplicitLod, true, true, IR(201, 6), IR(35159, 37), IR(0, 0), IR(242, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseFetch, true, true, IR(185, 5), IR(35196, 17), IR(0, 0), IR(242, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseGather, true, true, IR(195, 6), IR(35213, 18), IR(0, 0), IR(242, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseDrefGather, true, true, IR(195, 6), IR(35231, 22), IR(0, 0), IR(242, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageSparseTexelsResident, true, true, IR(160, 3), IR(35253, 26), IR(0, 0), IR(242, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpNoLine, false, false, IR(0, 0), IR(35279, 7), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpAtomicFlagTestAndSet, true, true, IR(226, 5), IR(35286, 21), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicFlagClear, false, false, IR(332, 3), IR(35307, 16), IR(0, 0), IR(0, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpImageSparseRead, true, true, IR(185, 5), IR(35323, 16), IR(0, 0), IR(242, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,0), 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpSizeOf, true, true, IR(160, 3), IR(35339, 7), IR(0, 0), IR(1, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpTypePipeStorage, true, false, IR(68, 1), IR(35346, 16), IR(0, 0), IR(243, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpConstantPipeStorage, true, true, IR(335, 5), IR(35362, 20), IR(0, 0), IR(243, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpCreatePipeFromPipeStorage, true, true, IR(160, 3), IR(35382, 26), IR(0, 0), IR(243, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kPipe},
  {spv::Op::OpGetKernelLocalSizeForSubgroupCount, true, true, IR(325, 7), IR(35408, 35), IR(0, 0), IR(170, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpGetKernelMaxNumSubgroups, true, true, IR(215, 6), IR(35443, 25), IR(0, 0), IR(170, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kDevice_Side_Enqueue},
  {spv::Op::OpTypeNamedBarrier, true, false, IR(68, 1), IR(35468, 17), IR(0, 0), IR(244, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpNamedBarrierInitialize, true, true, IR(160, 3), IR(35485, 23), IR(0, 0), IR(244, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpMemoryNamedBarrier, false, false, IR(332, 3), IR(35508, 19), IR(0, 0), IR(244, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpModuleProcessed, false, false, IR(11, 1), IR(35527, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,1), 0xffffffffu, PrintingClass::kDebug},
  {spv::Op::OpExecutionModeId, false, false, IR(65, 2), IR(35543, 16), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,2), 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpDecorateId, false, false, IR(163, 2), IR(35559, 11), IR(0, 0), IR(1, 0), IR(211, 1), SPV_SPIRV_VERSION_WORD(1,2), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpGroupNonUniformElect, true, true, IR(340, 3), IR(35570, 21), IR(0, 0), IR(79, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformAll, true, true, IR(274, 4), IR(35591, 19), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformAny, true, true, IR(274, 4), IR(35610, 19), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformAllEqual, true, true, IR(274, 4), IR(35629, 24), IR(0, 0), IR(245, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBroadcast, true, true, IR(278, 5), IR(35653, 25), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBroadcastFirst, true, true, IR(274, 4), IR(35678, 30), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBallot, true, true, IR(274, 4), IR(7132, 22), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformInverseBallot, true, true, IR(274, 4), IR(35708, 29), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBallotBitExtract, true, true, IR(278, 5), IR(35737, 32), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBallotBitCount, true, true, IR(283, 5), IR(35769, 30), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBallotFindLSB, true, true, IR(274, 4), IR(35799, 29), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBallotFindMSB, true, true, IR(274, 4), IR(35828, 29), IR(0, 0), IR(246, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformShuffle, true, true, IR(278, 5), IR(10414, 23), IR(0, 0), IR(247, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformShuffleXor, true, true, IR(278, 5), IR(35857, 26), IR(0, 0), IR(247, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformShuffleUp, true, true, IR(278, 5), IR(35883, 25), IR(0, 0), IR(248, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformShuffleDown, true, true, IR(278, 5), IR(35908, 27), IR(0, 0), IR(248, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformIAdd, true, true, IR(343, 6), IR(35935, 20), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformFAdd, true, true, IR(343, 6), IR(35955, 20), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformIMul, true, true, IR(343, 6), IR(35975, 20), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformFMul, true, true, IR(343, 6), IR(35995, 20), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformSMin, true, true, IR(343, 6), IR(36015, 20), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformUMin, true, true, IR(343, 6), IR(36035, 20), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformFMin, true, true, IR(343, 6), IR(36055, 20), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformSMax, true, true, IR(343, 6), IR(36075, 20), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformUMax, true, true, IR(343, 6), IR(36095, 20), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformFMax, true, true, IR(343, 6), IR(36115, 20), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBitwiseAnd, true, true, IR(343, 6), IR(36135, 26), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBitwiseOr, true, true, IR(343, 6), IR(36161, 25), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformBitwiseXor, true, true, IR(343, 6), IR(36186, 26), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformLogicalAnd, true, true, IR(343, 6), IR(36212, 26), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformLogicalOr, true, true, IR(343, 6), IR(36238, 25), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformLogicalXor, true, true, IR(343, 6), IR(36263, 26), IR(0, 0), IR(249, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformQuadBroadcast, true, true, IR(278, 5), IR(36289, 29), IR(0, 0), IR(252, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformQuadSwap, true, true, IR(278, 5), IR(36318, 24), IR(0, 0), IR(252, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,3), 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpCopyLogical, true, true, IR(160, 3), IR(36342, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpPtrEqual, true, true, IR(172, 4), IR(36354, 9), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpPtrNotEqual, true, true, IR(172, 4), IR(36363, 12), IR(0, 0), IR(1, 0), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpPtrDiff, true, true, IR(172, 4), IR(36375, 8), IR(0, 0), IR(253, 3), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpColorAttachmentReadEXT, true, true, IR(349, 4), IR(36383, 23), IR(0, 0), IR(162, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpDepthAttachmentReadEXT, true, true, IR(353, 3), IR(36406, 23), IR(0, 0), IR(171, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpStencilAttachmentReadEXT, true, true, IR(353, 3), IR(36429, 25), IR(0, 0), IR(172, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpTypeTensorARM, true, false, IR(356, 4), IR(36454, 14), IR(0, 0), IR(225, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTensorReadARM, true, true, IR(360, 5), IR(36510, 14), IR(0, 0), IR(225, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kTensor},
  {spv::Op::OpTensorWriteARM, false, false, IR(365, 4), IR(36524, 15), IR(0, 0), IR(225, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kTensor},
  {spv::Op::OpTensorQuerySizeARM, true, true, IR(172, 4), IR(36539, 19), IR(0, 0), IR(225, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kTensor},
  {spv::Op::OpGraphConstantARM, true, true, IR(369, 3), IR(36558, 17), IR(0, 0), IR(256, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpGraphEntryPointARM, false, false, IR(372, 3), IR(36575, 19), IR(0, 0), IR(256, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpGraphARM, true, true, IR(39, 2), IR(10705, 9), IR(0, 0), IR(256, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpGraphInputARM, true, true, IR(122, 4), IR(36594, 14), IR(0, 0), IR(256, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpGraphSetOutputARM, false, false, IR(375, 3), IR(36608, 18), IR(0, 0), IR(256, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpGraphEndARM, false, false, IR(0, 0), IR(36626, 12), IR(0, 0), IR(256, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGraph},
  {spv::Op::OpTypeGraphARM, true, false, IR(378, 3), IR(36638, 13), IR(0, 0), IR(256, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpBitcastExtractEXT, true, true, IR(172, 4), IR(10852, 18), IR(0, 0), IR(257, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpTerminateInvocation, false, false, IR(0, 0), IR(36651, 20), IR(0, 0), IR(3, 1), IR(221, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpTypeUntypedPointerKHR, true, false, IR(381, 2), IR(36671, 22), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpUntypedVariableKHR, true, true, IR(383, 5), IR(36693, 19), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpUntypedAccessChainKHR, true, true, IR(151, 5), IR(36712, 22), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpUntypedInBoundsAccessChainKHR, true, true, IR(151, 5), IR(36734, 30), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpSubgroupBallotKHR, true, true, IR(160, 3), IR(6893, 18), IR(0, 0), IR(258, 1), IR(2, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupFirstInvocationKHR, true, true, IR(160, 3), IR(36764, 27), IR(0, 0), IR(258, 1), IR(2, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpUntypedPtrAccessChainKHR, true, true, IR(388, 6), IR(36791, 25), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpUntypedInBoundsPtrAccessChainKHR, true, true, IR(388, 6), IR(36816, 33), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpUntypedArrayLengthKHR, true, true, IR(394, 5), IR(36849, 22), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpUntypedPrefetchKHR, false, false, IR(399, 5), IR(36871, 19), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpFmaKHR, true, true, IR(130, 5), IR(36890, 7), IR(0, 0), IR(259, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSubgroupAllKHR, true, true, IR(160, 3), IR(36897, 15), IR(0, 0), IR(260, 1), IR(42, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupAnyKHR, true, true, IR(160, 3), IR(36912, 15), IR(0, 0), IR(260, 1), IR(42, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupAllEqualKHR, true, true, IR(160, 3), IR(36927, 20), IR(0, 0), IR(260, 1), IR(42, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupNonUniformRotateKHR, true, true, IR(404, 6), IR(15930, 25), IR(0, 0), IR(261, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupReadInvocationKHR, true, true, IR(172, 4), IR(36947, 26), IR(0, 0), IR(258, 1), IR(2, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpExtInstWithForwardRefsKHR, true, true, IR(410, 5), IR(36973, 26), IR(0, 0), IR(1, 0), IR(222, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kExtension},
  {spv::Op::OpUntypedGroupAsyncCopyKHR, true, true, IR(415, 11), IR(36999, 25), IR(0, 0), IR(95, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpTraceRayKHR, false, false, IR(426, 11), IR(37024, 12), IR(0, 0), IR(62, 1), IR(28, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpExecuteCallableKHR, false, false, IR(36, 2), IR(37036, 19), IR(0, 0), IR(62, 1), IR(28, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertUToAccelerationStructureKHR, true, true, IR(160, 3), IR(37055, 35), IR(0, 0), IR(262, 2), IR(223, 2), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIgnoreIntersectionKHR, false, false, IR(0, 0), IR(37090, 22), IR(0, 0), IR(62, 1), IR(28, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTerminateRayKHR, false, false, IR(0, 0), IR(37112, 16), IR(0, 0), IR(62, 1), IR(28, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpSDot, true, true, IR(437, 5), IR(37175, 5), IR(177, 1), IR(264, 1), IR(159, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpUDot, true, true, IR(437, 5), IR(37188, 5), IR(178, 1), IR(264, 1), IR(159, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSUDot, true, true, IR(437, 5), IR(37201, 6), IR(179, 1), IR(264, 1), IR(159, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSDotAccSat, true, true, IR(442, 6), IR(37216, 11), IR(180, 1), IR(264, 1), IR(159, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpUDotAccSat, true, true, IR(442, 6), IR(37241, 11), IR(181, 1), IR(264, 1), IR(159, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpSUDotAccSat, true, true, IR(442, 6), IR(37266, 12), IR(182, 1), IR(264, 1), IR(159, 1), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpTypeCooperativeMatrixKHR, true, false, IR(448, 6), IR(37293, 25), IR(0, 0), IR(89, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpCooperativeMatrixLoadKHR, true, true, IR(454, 6), IR(37318, 25), IR(0, 0), IR(89, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCooperativeMatrixStoreKHR, false, false, IR(460, 5), IR(37343, 26), IR(0, 0), IR(89, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCooperativeMatrixMulAddKHR, true, true, IR(465, 6), IR(37423, 27), IR(0, 0), IR(89, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpCooperativeMatrixLengthKHR, true, true, IR(160, 3), IR(37450, 27), IR(0, 0), IR(89, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpConstantCompositeReplicateEXT, true, true, IR(160, 3), IR(37477, 30), IR(0, 0), IR(265, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantCompositeReplicateEXT, true, true, IR(160, 3), IR(37507, 34), IR(0, 0), IR(265, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpCompositeConstructReplicateEXT, true, true, IR(160, 3), IR(37541, 31), IR(0, 0), IR(265, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpTypeRayQueryKHR, true, false, IR(68, 1), IR(37572, 16), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpRayQueryInitializeKHR, false, false, IR(471, 8), IR(37588, 22), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryTerminateKHR, false, false, IR(10, 1), IR(37610, 21), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGenerateIntersectionKHR, false, false, IR(36, 2), IR(37631, 32), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryConfirmIntersectionKHR, false, false, IR(10, 1), IR(37663, 31), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryProceedKHR, true, true, IR(160, 3), IR(37694, 19), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionTypeKHR, true, true, IR(172, 4), IR(37713, 31), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpImageSampleWeightedQCOM, true, true, IR(130, 5), IR(37744, 24), IR(0, 0), IR(266, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBoxFilterQCOM, true, true, IR(130, 5), IR(37768, 19), IR(0, 0), IR(267, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBlockMatchSSDQCOM, true, true, IR(325, 7), IR(37787, 23), IR(0, 0), IR(268, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBlockMatchSADQCOM, true, true, IR(325, 7), IR(37810, 23), IR(0, 0), IR(268, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpBitCastArrayQCOM, true, true, IR(160, 3), IR(37833, 17), IR(0, 0), IR(269, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpImageBlockMatchWindowSSDQCOM, true, true, IR(325, 7), IR(37850, 29), IR(0, 0), IR(270, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBlockMatchWindowSADQCOM, true, true, IR(325, 7), IR(37879, 29), IR(0, 0), IR(270, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBlockMatchGatherSSDQCOM, true, true, IR(325, 7), IR(37908, 29), IR(0, 0), IR(270, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpImageBlockMatchGatherSADQCOM, true, true, IR(325, 7), IR(37937, 29), IR(0, 0), IR(270, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpBFloat16MulAddQCOM, true, true, IR(130, 5), IR(11625, 19), IR(0, 0), IR(271, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kArithmetic},
  {spv::Op::OpCompositeConstructCoopMatQCOM, true, true, IR(160, 3), IR(37966, 30), IR(0, 0), IR(269, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpCompositeExtractCoopMatQCOM, true, true, IR(160, 3), IR(37996, 28), IR(0, 0), IR(269, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpExtractSubArrayQCOM, true, true, IR(172, 4), IR(38024, 20), IR(0, 0), IR(269, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpImageGatherQCOM, true, true, IR(479, 7), IR(38044, 16), IR(0, 0), IR(272, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpGroupIAddNonUniformAMD, true, true, IR(283, 5), IR(38060, 23), IR(0, 0), IR(241, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFAddNonUniformAMD, true, true, IR(283, 5), IR(38083, 23), IR(0, 0), IR(241, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFMinNonUniformAMD, true, true, IR(283, 5), IR(38106, 23), IR(0, 0), IR(241, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupUMinNonUniformAMD, true, true, IR(283, 5), IR(38129, 23), IR(0, 0), IR(241, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupSMinNonUniformAMD, true, true, IR(283, 5), IR(38152, 23), IR(0, 0), IR(241, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFMaxNonUniformAMD, true, true, IR(283, 5), IR(38175, 23), IR(0, 0), IR(241, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupUMaxNonUniformAMD, true, true, IR(283, 5), IR(38198, 23), IR(0, 0), IR(241, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupSMaxNonUniformAMD, true, true, IR(283, 5), IR(38221, 23), IR(0, 0), IR(241, 1), IR(33, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpFragmentMaskFetchAMD, true, true, IR(172, 4), IR(38244, 21), IR(0, 0), IR(274, 1), IR(63, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFragmentFetchAMD, true, true, IR(130, 5), IR(38265, 17), IR(0, 0), IR(274, 1), IR(63, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpReadClockKHR, true, true, IR(340, 3), IR(38282, 13), IR(0, 0), IR(275, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpAllocateNodePayloadsAMDX, true, true, IR(278, 5), IR(38295, 25), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpEnqueueNodePayloadsAMDX, false, false, IR(10, 1), IR(38320, 24), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeNodePayloadArrayAMDX, true, false, IR(87, 2), IR(38344, 25), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFinishWritingNodePayloadAMDX, true, true, IR(160, 3), IR(38369, 29), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpNodePayloadArrayLengthAMDX, true, true, IR(160, 3), IR(38398, 27), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIsNodePayloadValidAMDX, true, true, IR(172, 4), IR(38425, 23), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConstantStringAMDX, true, false, IR(50, 2), IR(38448, 19), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpSpecConstantStringAMDX, true, false, IR(50, 2), IR(38467, 23), IR(0, 0), IR(43, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpGroupNonUniformQuadAllKHR, true, true, IR(160, 3), IR(38490, 26), IR(0, 0), IR(180, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpGroupNonUniformQuadAnyKHR, true, true, IR(160, 3), IR(38516, 26), IR(0, 0), IR(180, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpTypeBufferEXT, true, false, IR(381, 2), IR(38542, 14), IR(0, 0), IR(44, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpBufferPointerEXT, true, true, IR(160, 3), IR(38556, 17), IR(0, 0), IR(44, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpAbortKHR, false, false, IR(36, 2), IR(11962, 9), IR(0, 0), IR(276, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpUntypedImageTexelPointerEXT, true, true, IR(215, 6), IR(38573, 28), IR(0, 0), IR(44, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpMemberDecorateIdEXT, false, false, IR(165, 3), IR(38601, 20), IR(0, 0), IR(44, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpConstantSizeOfEXT, true, true, IR(160, 3), IR(38621, 18), IR(0, 0), IR(44, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConstantDataKHR, true, true, IR(486, 3), IR(11971, 16), IR(0, 0), IR(132, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantDataKHR, true, true, IR(486, 3), IR(38639, 20), IR(0, 0), IR(132, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpPoisonKHR, true, true, IR(39, 2), IR(38659, 10), IR(0, 0), IR(181, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpFreezeKHR, true, true, IR(160, 3), IR(38669, 10), IR(0, 0), IR(181, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpGetInstanceCustomIndexAtLevelAMDX, true, true, IR(160, 3), IR(38679, 34), IR(0, 0), IR(45, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpGetInstanceIdAtLevelAMDX, true, true, IR(160, 3), IR(38713, 25), IR(0, 0), IR(45, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpGetObjectToWorldAtLevelAMDX, true, true, IR(160, 3), IR(38738, 28), IR(0, 0), IR(45, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpGetWorldToObjectAtLevelAMDX, true, true, IR(160, 3), IR(38766, 28), IR(0, 0), IR(45, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceLevelAMDX, true, true, IR(172, 4), IR(38794, 41), IR(0, 0), IR(277, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceCustomIndexAtLevelAMDX, true, true, IR(130, 5), IR(38835, 54), IR(0, 0), IR(277, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceIdAtLevelAMDX, true, true, IR(130, 5), IR(38889, 45), IR(0, 0), IR(277, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionObjectToWorldAtLevelAMDX, true, true, IR(130, 5), IR(38934, 48), IR(0, 0), IR(277, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionWorldToObjectAtLevelAMDX, true, true, IR(130, 5), IR(38982, 48), IR(0, 0), IR(277, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordHitMotionNV, false, false, IR(489, 14), IR(39030, 27), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordHitWithIndexMotionNV, false, false, IR(503, 13), IR(39057, 36), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordMissMotionNV, false, false, IR(516, 7), IR(39093, 28), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldToObjectNV, true, true, IR(160, 3), IR(39121, 28), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectToWorldNV, true, true, IR(160, 3), IR(39149, 28), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectRayDirectionNV, true, true, IR(160, 3), IR(39177, 33), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectRayOriginNV, true, true, IR(160, 3), IR(39210, 30), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceRayMotionNV, false, false, IR(503, 13), IR(39240, 26), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetShaderRecordBufferHandleNV, true, true, IR(160, 3), IR(39266, 39), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetShaderBindingTableRecordIndexNV, true, true, IR(160, 3), IR(39305, 44), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordEmptyNV, false, false, IR(10, 1), IR(39349, 23), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceRayNV, false, false, IR(523, 12), IR(39372, 20), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordHitNV, false, false, IR(503, 13), IR(39392, 21), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordHitWithIndexNV, false, false, IR(523, 12), IR(39413, 30), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordMissNV, false, false, IR(535, 6), IR(39443, 22), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectExecuteShaderNV, false, false, IR(36, 2), IR(39465, 25), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetCurrentTimeNV, true, true, IR(160, 3), IR(39490, 26), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetAttributesNV, false, false, IR(36, 2), IR(39516, 25), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetHitKindNV, true, true, IR(160, 3), IR(39541, 22), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetPrimitiveIndexNV, true, true, IR(160, 3), IR(39563, 29), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetGeometryIndexNV, true, true, IR(160, 3), IR(39592, 28), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetInstanceIdNV, true, true, IR(160, 3), IR(39620, 25), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetInstanceCustomIndexNV, true, true, IR(160, 3), IR(39645, 34), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldRayDirectionNV, true, true, IR(160, 3), IR(39679, 32), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldRayOriginNV, true, true, IR(160, 3), IR(39711, 29), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetRayTMaxNV, true, true, IR(160, 3), IR(39740, 22), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetRayTMinNV, true, true, IR(160, 3), IR(39762, 22), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsEmptyNV, true, true, IR(160, 3), IR(39784, 19), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsHitNV, true, true, IR(160, 3), IR(39803, 17), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsMissNV, true, true, IR(160, 3), IR(39820, 18), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpReorderThreadWithHitObjectNV, false, false, IR(541, 3), IR(39838, 29), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpReorderThreadWithHintNV, false, false, IR(36, 2), IR(39867, 24), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeHitObjectNV, true, false, IR(68, 1), IR(39891, 16), IR(0, 0), IR(138, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpImageSampleFootprintNV, true, true, IR(479, 7), IR(39907, 23), IR(0, 0), IR(278, 1), IR(83, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpTypeVectorIdEXT, true, false, IR(89, 3), IR(39930, 16), IR(183, 1), IR(279, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpCooperativeVectorMatrixMulNV, true, true, IR(544, 13), IR(39970, 29), IR(0, 0), IR(281, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeVectorOuterProductAccumulateNV, false, false, IR(557, 7), IR(39999, 42), IR(0, 0), IR(282, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeVectorReduceSumAccumulateNV, false, false, IR(33, 3), IR(40041, 39), IR(0, 0), IR(282, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeVectorMatrixMulAddNV, true, true, IR(564, 16), IR(40080, 32), IR(0, 0), IR(281, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixConvertUseEXT, true, true, IR(160, 3), IR(40112, 31), IR(184, 1), IR(283, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpEmitMeshTasksEXT, false, false, IR(580, 4), IR(40170, 17), IR(0, 0), IR(55, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpSetMeshOutputsEXT, false, false, IR(36, 2), IR(40187, 18), IR(0, 0), IR(55, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpGroupNonUniformPartitionEXT, true, true, IR(160, 3), IR(40205, 28), IR(185, 1), IR(206, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kNon_Uniform},
  {spv::Op::OpWritePackedPrimitiveIndices4x8NV, false, false, IR(36, 2), IR(40260, 33), IR(0, 0), IR(52, 1), IR(18, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFetchMicroTriangleVertexPositionNV, true, true, IR(325, 7), IR(40293, 35), IR(0, 0), IR(285, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFetchMicroTriangleVertexBarycentricNV, true, true, IR(325, 7), IR(40328, 38), IR(0, 0), IR(285, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeVectorLoadNV, true, true, IR(584, 5), IR(40366, 24), IR(0, 0), IR(281, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCooperativeVectorStoreNV, false, false, IR(589, 4), IR(40390, 25), IR(0, 0), IR(281, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpHitObjectRecordFromQueryEXT, false, false, IR(593, 5), IR(40415, 28), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordMissEXT, false, false, IR(516, 7), IR(40443, 23), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordMissMotionEXT, false, false, IR(471, 8), IR(40466, 29), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetIntersectionTriangleVertexPositionsEXT, true, true, IR(160, 3), IR(40495, 51), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetRayFlagsEXT, true, true, IR(160, 3), IR(40546, 24), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectSetShaderBindingTableRecordIndexEXT, false, false, IR(36, 2), IR(40570, 45), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectReorderExecuteShaderEXT, false, false, IR(598, 4), IR(40615, 33), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceReorderExecuteEXT, false, false, IR(602, 14), IR(40648, 32), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceMotionReorderExecuteEXT, false, false, IR(616, 15), IR(40680, 38), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeHitObjectEXT, true, false, IR(68, 1), IR(40718, 17), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpReorderThreadWithHintEXT, false, false, IR(36, 2), IR(40735, 25), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpReorderThreadWithHitObjectEXT, false, false, IR(541, 3), IR(40760, 30), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceRayEXT, false, false, IR(523, 12), IR(40790, 21), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectTraceRayMotionEXT, false, false, IR(503, 13), IR(40811, 27), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectRecordEmptyEXT, false, false, IR(10, 1), IR(40838, 24), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectExecuteShaderEXT, false, false, IR(36, 2), IR(40862, 26), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetCurrentTimeEXT, true, true, IR(160, 3), IR(40888, 27), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetAttributesEXT, false, false, IR(36, 2), IR(40915, 26), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetHitKindEXT, true, true, IR(160, 3), IR(40941, 23), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetPrimitiveIndexEXT, true, true, IR(160, 3), IR(40964, 30), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetGeometryIndexEXT, true, true, IR(160, 3), IR(40994, 29), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetInstanceIdEXT, true, true, IR(160, 3), IR(41023, 26), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetInstanceCustomIndexEXT, true, true, IR(160, 3), IR(41049, 35), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectRayOriginEXT, true, true, IR(160, 3), IR(41084, 31), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectRayDirectionEXT, true, true, IR(160, 3), IR(41115, 34), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldRayDirectionEXT, true, true, IR(160, 3), IR(41149, 33), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldRayOriginEXT, true, true, IR(160, 3), IR(41182, 30), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetObjectToWorldEXT, true, true, IR(160, 3), IR(41212, 29), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetWorldToObjectEXT, true, true, IR(160, 3), IR(41241, 29), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetRayTMaxEXT, true, true, IR(160, 3), IR(41270, 23), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpReportIntersectionKHR, true, true, IR(172, 4), IR(41293, 22), IR(186, 1), IR(56, 2), IR(24, 2), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIgnoreIntersectionNV, false, false, IR(0, 0), IR(41336, 21), IR(0, 0), IR(58, 1), IR(26, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTerminateRayNV, false, false, IR(0, 0), IR(41357, 15), IR(0, 0), IR(58, 1), IR(26, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTraceNV, false, false, IR(426, 11), IR(41372, 8), IR(0, 0), IR(58, 1), IR(26, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTraceMotionNV, false, false, IR(523, 12), IR(41380, 14), IR(0, 0), IR(59, 1), IR(27, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTraceRayMotionNV, false, false, IR(523, 12), IR(41394, 17), IR(0, 0), IR(59, 1), IR(27, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionTriangleVertexPositionsKHR, true, true, IR(172, 4), IR(41411, 50), IR(0, 0), IR(286, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeAccelerationStructureKHR, true, false, IR(68, 1), IR(41461, 29), IR(187, 1), IR(287, 4), IR(225, 4), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpExecuteCallableNV, false, false, IR(36, 2), IR(41518, 18), IR(0, 0), IR(58, 1), IR(26, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionClusterIdNV, true, true, IR(172, 4), IR(41536, 35), IR(188, 1), IR(66, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetClusterIdNV, true, true, IR(160, 3), IR(41594, 24), IR(0, 0), IR(66, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetRayTMinEXT, true, true, IR(160, 3), IR(41618, 23), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetShaderBindingTableRecordIndexEXT, true, true, IR(160, 3), IR(41641, 45), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetShaderRecordBufferHandleEXT, true, true, IR(160, 3), IR(41686, 40), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsEmptyEXT, true, true, IR(160, 3), IR(41726, 20), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsHitEXT, true, true, IR(160, 3), IR(41746, 18), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsMissEXT, true, true, IR(160, 3), IR(41764, 19), IR(0, 0), IR(139, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTypeCooperativeMatrixNV, true, false, IR(631, 5), IR(41783, 24), IR(0, 0), IR(291, 1), IR(91, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpCooperativeMatrixLoadNV, true, true, IR(636, 6), IR(41807, 24), IR(0, 0), IR(291, 1), IR(91, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixStoreNV, false, false, IR(642, 5), IR(41831, 25), IR(0, 0), IR(291, 1), IR(91, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixMulAddNV, true, true, IR(130, 5), IR(41856, 26), IR(0, 0), IR(291, 1), IR(91, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixLengthNV, true, true, IR(160, 3), IR(41882, 26), IR(0, 0), IR(291, 1), IR(91, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixGetCoordinateEXT, true, true, IR(172, 4), IR(14192, 34), IR(0, 0), IR(292, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpBeginInvocationInterlockEXT, false, false, IR(0, 0), IR(41908, 28), IR(0, 0), IR(293, 3), IR(92, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpEndInvocationInterlockEXT, false, false, IR(0, 0), IR(41936, 26), IR(0, 0), IR(293, 3), IR(92, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixReduceEXT, true, true, IR(647, 5), IR(42005, 27), IR(189, 1), IR(296, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpCooperativeMatrixLoadTensorNV, true, true, IR(652, 7), IR(42133, 30), IR(0, 0), IR(223, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCooperativeMatrixStoreTensorNV, false, false, IR(659, 5), IR(42163, 31), IR(0, 0), IR(223, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpCooperativeMatrixPerElementOpEXT, true, true, IR(151, 5), IR(42194, 33), IR(190, 1), IR(297, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kFunction},
  {spv::Op::OpTypeTensorLayoutNV, true, false, IR(89, 3), IR(42259, 19), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeTensorViewNV, true, false, IR(664, 4), IR(42278, 17), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpCreateTensorLayoutNV, true, true, IR(39, 2), IR(42295, 21), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorLayoutSetDimensionNV, true, true, IR(122, 4), IR(42316, 27), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorLayoutSetStrideNV, true, true, IR(122, 4), IR(42343, 24), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorLayoutSliceNV, true, true, IR(122, 4), IR(42367, 20), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorLayoutSetClampValueNV, true, true, IR(172, 4), IR(42387, 28), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCreateTensorViewNV, true, true, IR(39, 2), IR(42415, 19), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorViewSetDimensionNV, true, true, IR(122, 4), IR(42434, 25), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorViewSetStrideNV, true, true, IR(122, 4), IR(42459, 22), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpDemoteToHelperInvocation, false, false, IR(0, 0), IR(13546, 25), IR(47, 1), IR(299, 1), IR(0, 0), SPV_SPIRV_VERSION_WORD(1,6), 0xffffffffu, PrintingClass::kControl_Flow},
  {spv::Op::OpIsHelperInvocationEXT, true, true, IR(39, 2), IR(42481, 22), IR(0, 0), IR(299, 1), IR(93, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorViewSetClipNV, true, true, IR(325, 7), IR(42503, 20), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpTensorLayoutSetBlockSizeNV, true, true, IR(122, 4), IR(42523, 27), IR(0, 0), IR(298, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpCooperativeMatrixTransposeNV, true, true, IR(160, 3), IR(42550, 29), IR(0, 0), IR(300, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertUToImageNV, true, true, IR(160, 3), IR(42579, 18), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertUToSamplerNV, true, true, IR(160, 3), IR(42597, 20), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertImageToUNV, true, true, IR(160, 3), IR(42617, 18), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertSamplerToUNV, true, true, IR(160, 3), IR(42635, 20), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertUToSampledImageNV, true, true, IR(160, 3), IR(42655, 25), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConvertSampledImageToUNV, true, true, IR(160, 3), IR(42680, 25), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpSamplerImageAddressingModeNV, false, false, IR(0, 1), IR(42705, 29), IR(0, 0), IR(140, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRawAccessChainNV, true, true, IR(668, 7), IR(42786, 17), IR(0, 0), IR(213, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpRayQueryGetIntersectionSpherePositionNV, true, true, IR(172, 4), IR(42803, 40), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionSphereRadiusNV, true, true, IR(172, 4), IR(42843, 38), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionLSSPositionsNV, true, true, IR(172, 4), IR(42881, 38), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionLSSRadiiNV, true, true, IR(172, 4), IR(42919, 34), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionLSSHitValueNV, true, true, IR(172, 4), IR(42953, 37), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetSpherePositionNV, true, true, IR(160, 3), IR(42990, 29), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetSphereRadiusNV, true, true, IR(160, 3), IR(43019, 27), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetLSSPositionsNV, true, true, IR(160, 3), IR(43046, 27), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectGetLSSRadiiNV, true, true, IR(160, 3), IR(43073, 23), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsSphereHitNV, true, true, IR(160, 3), IR(43096, 23), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpHitObjectIsLSSHitNV, true, true, IR(160, 3), IR(43119, 20), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryIsSphereHitNV, true, true, IR(172, 4), IR(43139, 22), IR(0, 0), IR(63, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryIsLSSHitNV, true, true, IR(172, 4), IR(43161, 19), IR(0, 0), IR(64, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpSubgroupShuffleINTEL, true, true, IR(172, 4), IR(14277, 21), IR(0, 0), IR(301, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupShuffleDownINTEL, true, true, IR(130, 5), IR(43180, 25), IR(0, 0), IR(301, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupShuffleUpINTEL, true, true, IR(130, 5), IR(43205, 23), IR(0, 0), IR(301, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupShuffleXorINTEL, true, true, IR(172, 4), IR(43228, 24), IR(0, 0), IR(301, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupBlockReadINTEL, true, true, IR(160, 3), IR(43252, 23), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupBlockWriteINTEL, false, false, IR(36, 2), IR(43275, 24), IR(0, 0), IR(302, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupImageBlockReadINTEL, true, true, IR(172, 4), IR(43299, 28), IR(0, 0), IR(303, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupImageBlockWriteINTEL, false, false, IR(33, 3), IR(43327, 29), IR(0, 0), IR(303, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupImageMediaBlockReadINTEL, true, true, IR(215, 6), IR(43356, 33), IR(0, 0), IR(304, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupImageMediaBlockWriteINTEL, false, false, IR(675, 5), IR(43389, 34), IR(0, 0), IR(304, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpUCountLeadingZerosINTEL, true, true, IR(160, 3), IR(43423, 24), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUCountTrailingZerosINTEL, true, true, IR(160, 3), IR(43447, 25), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpAbsISubINTEL, true, true, IR(172, 4), IR(43472, 13), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpAbsUSubINTEL, true, true, IR(172, 4), IR(43485, 13), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIAddSatINTEL, true, true, IR(172, 4), IR(43498, 13), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUAddSatINTEL, true, true, IR(172, 4), IR(43511, 13), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIAverageINTEL, true, true, IR(172, 4), IR(43524, 14), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUAverageINTEL, true, true, IR(172, 4), IR(43538, 14), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIAverageRoundedINTEL, true, true, IR(172, 4), IR(43552, 21), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUAverageRoundedINTEL, true, true, IR(172, 4), IR(43573, 21), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpISubSatINTEL, true, true, IR(172, 4), IR(43594, 13), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUSubSatINTEL, true, true, IR(172, 4), IR(43607, 13), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpIMul32x16INTEL, true, true, IR(172, 4), IR(43620, 15), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpUMul32x16INTEL, true, true, IR(172, 4), IR(43635, 15), IR(0, 0), IR(305, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpConstantFunctionPointerINTEL, true, true, IR(160, 3), IR(43650, 29), IR(0, 0), IR(221, 1), IR(116, 1), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFunctionPointerCallINTEL, true, true, IR(107, 3), IR(43679, 25), IR(0, 0), IR(221, 1), IR(116, 1), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpAsmTargetINTEL, true, false, IR(50, 2), IR(43704, 15), IR(0, 0), IR(144, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpAsmINTEL, true, true, IR(680, 6), IR(14495, 9), IR(0, 0), IR(144, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpAsmCallINTEL, true, true, IR(122, 4), IR(43719, 13), IR(0, 0), IR(144, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpAtomicFMinEXT, true, true, IR(235, 6), IR(43732, 14), IR(0, 0), IR(306, 4), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAtomicFMaxEXT, true, true, IR(235, 6), IR(43746, 14), IR(0, 0), IR(306, 4), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpAssumeTrueKHR, false, false, IR(10, 1), IR(43760, 14), IR(0, 0), IR(310, 1), IR(120, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpExpectKHR, true, true, IR(172, 4), IR(43774, 10), IR(0, 0), IR(310, 1), IR(120, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpDecorateString, false, false, IR(163, 2), IR(43784, 15), IR(191, 1), IR(1, 0), IR(229, 2), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpMemberDecorateString, false, false, IR(165, 3), IR(43820, 21), IR(192, 1), IR(1, 0), IR(229, 2), SPV_SPIRV_VERSION_WORD(1,4), 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpVmeImageINTEL, true, true, IR(172, 4), IR(43868, 14), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeVmeImageINTEL, true, false, IR(87, 2), IR(43882, 18), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImePayloadINTEL, true, false, IR(68, 1), IR(43900, 23), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcRefPayloadINTEL, true, false, IR(68, 1), IR(43923, 23), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcSicPayloadINTEL, true, false, IR(68, 1), IR(43946, 23), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcMcePayloadINTEL, true, false, IR(68, 1), IR(43969, 23), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcMceResultINTEL, true, false, IR(68, 1), IR(43992, 22), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImeResultINTEL, true, false, IR(68, 1), IR(44014, 22), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImeResultSingleReferenceStreamoutINTEL, true, false, IR(68, 1), IR(44036, 46), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImeResultDualReferenceStreamoutINTEL, true, false, IR(68, 1), IR(44082, 44), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImeSingleReferenceStreaminINTEL, true, false, IR(68, 1), IR(44126, 39), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcImeDualReferenceStreaminINTEL, true, false, IR(68, 1), IR(44165, 37), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcRefResultINTEL, true, false, IR(68, 1), IR(44202, 22), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeAvcSicResultINTEL, true, false, IR(68, 1), IR(44224, 22), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultInterBaseMultiReferencePenaltyINTEL, true, true, IR(172, 4), IR(44246, 60), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetInterBaseMultiReferencePenaltyINTEL, true, true, IR(172, 4), IR(44306, 53), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultInterShapePenaltyINTEL, true, true, IR(172, 4), IR(44359, 47), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetInterShapePenaltyINTEL, true, true, IR(172, 4), IR(44406, 40), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultInterDirectionPenaltyINTEL, true, true, IR(172, 4), IR(44446, 51), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetInterDirectionPenaltyINTEL, true, true, IR(172, 4), IR(44497, 44), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultIntraLumaShapePenaltyINTEL, true, true, IR(172, 4), IR(44541, 51), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultInterMotionVectorCostTableINTEL, true, true, IR(172, 4), IR(44592, 56), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultHighPenaltyCostTableINTEL, true, true, IR(39, 2), IR(44648, 50), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultMediumPenaltyCostTableINTEL, true, true, IR(39, 2), IR(44698, 52), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultLowPenaltyCostTableINTEL, true, true, IR(39, 2), IR(44750, 49), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetMotionVectorCostFunctionINTEL, true, true, IR(215, 6), IR(44799, 47), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultIntraLumaModePenaltyINTEL, true, true, IR(172, 4), IR(44846, 50), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultNonDcLumaIntraPenaltyINTEL, true, true, IR(39, 2), IR(44896, 51), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetDefaultIntraChromaModeBasePenaltyINTEL, true, true, IR(39, 2), IR(44947, 56), IR(0, 0), IR(314, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetAcOnlyHaarINTEL, true, true, IR(160, 3), IR(45003, 33), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetSourceInterlacedFieldPolarityINTEL, true, true, IR(172, 4), IR(45036, 52), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetSingleReferenceInterlacedFieldPolarityINTEL, true, true, IR(172, 4), IR(45088, 61), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceSetDualReferenceInterlacedFieldPolaritiesINTEL, true, true, IR(130, 5), IR(45149, 61), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToImePayloadINTEL, true, true, IR(160, 3), IR(45210, 39), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToImeResultINTEL, true, true, IR(160, 3), IR(45249, 38), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToRefPayloadINTEL, true, true, IR(160, 3), IR(45287, 39), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToRefResultINTEL, true, true, IR(160, 3), IR(45326, 38), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToSicPayloadINTEL, true, true, IR(160, 3), IR(45364, 39), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceConvertToSicResultINTEL, true, true, IR(160, 3), IR(45403, 38), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetMotionVectorsINTEL, true, true, IR(160, 3), IR(45441, 36), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterDistortionsINTEL, true, true, IR(160, 3), IR(45477, 39), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetBestInterDistortionsINTEL, true, true, IR(160, 3), IR(45516, 43), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterMajorShapeINTEL, true, true, IR(160, 3), IR(45559, 38), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterMinorShapeINTEL, true, true, IR(160, 3), IR(45597, 38), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterDirectionsINTEL, true, true, IR(160, 3), IR(45635, 38), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterMotionVectorCountINTEL, true, true, IR(160, 3), IR(45673, 45), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterReferenceIdsINTEL, true, true, IR(160, 3), IR(45718, 40), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcMceGetInterReferenceInterlacedFieldPolaritiesINTEL, true, true, IR(130, 5), IR(45758, 62), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeInitializeINTEL, true, true, IR(130, 5), IR(45820, 30), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetSingleReferenceINTEL, true, true, IR(130, 5), IR(45850, 38), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetDualReferenceINTEL, true, true, IR(215, 6), IR(45888, 36), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeRefWindowSizeINTEL, true, true, IR(172, 4), IR(45924, 33), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeAdjustRefOffsetINTEL, true, true, IR(215, 6), IR(45957, 35), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeConvertToMcePayloadINTEL, true, true, IR(160, 3), IR(45992, 39), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetMaxMotionVectorCountINTEL, true, true, IR(172, 4), IR(46031, 43), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetUnidirectionalMixDisableINTEL, true, true, IR(160, 3), IR(46074, 47), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetEarlySearchTerminationThresholdINTEL, true, true, IR(172, 4), IR(46121, 54), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeSetWeightedSadINTEL, true, true, IR(172, 4), IR(46175, 34), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithSingleReferenceINTEL, true, true, IR(130, 5), IR(46209, 47), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithDualReferenceINTEL, true, true, IR(215, 6), IR(46256, 45), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithSingleReferenceStreaminINTEL, true, true, IR(215, 6), IR(46301, 55), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithDualReferenceStreaminINTEL, true, true, IR(325, 7), IR(46356, 53), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithSingleReferenceStreamoutINTEL, true, true, IR(130, 5), IR(46409, 56), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithDualReferenceStreamoutINTEL, true, true, IR(215, 6), IR(46465, 54), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithSingleReferenceStreaminoutINTEL, true, true, IR(215, 6), IR(46519, 58), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeEvaluateWithDualReferenceStreaminoutINTEL, true, true, IR(325, 7), IR(46577, 56), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeConvertToMceResultINTEL, true, true, IR(160, 3), IR(46633, 38), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetSingleReferenceStreaminINTEL, true, true, IR(160, 3), IR(46671, 46), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetDualReferenceStreaminINTEL, true, true, IR(160, 3), IR(46717, 44), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeStripSingleReferenceStreamoutINTEL, true, true, IR(160, 3), IR(46761, 49), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeStripDualReferenceStreamoutINTEL, true, true, IR(160, 3), IR(46810, 47), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutSingleReferenceMajorShapeMotionVectorsINTEL, true, true, IR(172, 4), IR(46857, 70), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutSingleReferenceMajorShapeDistortionsINTEL, true, true, IR(172, 4), IR(46927, 68), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutSingleReferenceMajorShapeReferenceIdsINTEL, true, true, IR(172, 4), IR(46995, 69), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutDualReferenceMajorShapeMotionVectorsINTEL, true, true, IR(130, 5), IR(47064, 68), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutDualReferenceMajorShapeDistortionsINTEL, true, true, IR(130, 5), IR(47132, 66), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetStreamoutDualReferenceMajorShapeReferenceIdsINTEL, true, true, IR(130, 5), IR(47198, 67), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetBorderReachedINTEL, true, true, IR(172, 4), IR(47265, 36), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetTruncatedSearchIndicationINTEL, true, true, IR(160, 3), IR(47301, 48), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetUnidirectionalEarlySearchTerminationINTEL, true, true, IR(160, 3), IR(47349, 59), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetWeightingPatternMinimumMotionVectorINTEL, true, true, IR(160, 3), IR(47408, 58), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcImeGetWeightingPatternMinimumDistortionINTEL, true, true, IR(160, 3), IR(47466, 56), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcFmeInitializeINTEL, true, true, IR(686, 9), IR(47522, 30), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcBmeInitializeINTEL, true, true, IR(695, 10), IR(47552, 30), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefConvertToMcePayloadINTEL, true, true, IR(160, 3), IR(47582, 39), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefSetBidirectionalMixDisableINTEL, true, true, IR(160, 3), IR(47621, 46), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefSetBilinearFilterEnableINTEL, true, true, IR(160, 3), IR(47667, 43), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefEvaluateWithSingleReferenceINTEL, true, true, IR(130, 5), IR(47710, 47), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefEvaluateWithDualReferenceINTEL, true, true, IR(215, 6), IR(47757, 45), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefEvaluateWithMultiReferenceINTEL, true, true, IR(130, 5), IR(47802, 46), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefEvaluateWithMultiReferenceInterlacedINTEL, true, true, IR(215, 6), IR(47848, 56), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcRefConvertToMceResultINTEL, true, true, IR(160, 3), IR(47904, 38), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicInitializeINTEL, true, true, IR(160, 3), IR(47942, 30), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicConfigureSkcINTEL, true, true, IR(288, 8), IR(47972, 32), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicConfigureIpeLumaINTEL, true, true, IR(695, 10), IR(48004, 36), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicConfigureIpeLumaChromaINTEL, true, true, IR(705, 13), IR(48040, 42), IR(0, 0), IR(314, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetMotionVectorMaskINTEL, true, true, IR(172, 4), IR(48082, 39), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicConvertToMcePayloadINTEL, true, true, IR(160, 3), IR(48121, 39), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetIntraLumaShapePenaltyINTEL, true, true, IR(172, 4), IR(48160, 44), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetIntraLumaModeCostFunctionINTEL, true, true, IR(215, 6), IR(48204, 48), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetIntraChromaModeCostFunctionINTEL, true, true, IR(172, 4), IR(48252, 50), IR(0, 0), IR(314, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetBilinearFilterEnableINTEL, true, true, IR(160, 3), IR(48302, 43), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetSkcForwardTransformEnableINTEL, true, true, IR(172, 4), IR(48345, 48), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicSetBlockBasedRawSkipSadINTEL, true, true, IR(172, 4), IR(48393, 43), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicEvaluateIpeINTEL, true, true, IR(172, 4), IR(48436, 31), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicEvaluateWithSingleReferenceINTEL, true, true, IR(130, 5), IR(48467, 47), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicEvaluateWithDualReferenceINTEL, true, true, IR(215, 6), IR(48514, 45), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicEvaluateWithMultiReferenceINTEL, true, true, IR(130, 5), IR(48559, 46), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicEvaluateWithMultiReferenceInterlacedINTEL, true, true, IR(215, 6), IR(48605, 56), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicConvertToMceResultINTEL, true, true, IR(160, 3), IR(48661, 38), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetIpeLumaShapeINTEL, true, true, IR(160, 3), IR(48699, 35), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetBestIpeLumaDistortionINTEL, true, true, IR(160, 3), IR(48734, 44), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetBestIpeChromaDistortionINTEL, true, true, IR(160, 3), IR(48778, 46), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetPackedIpeLumaModesINTEL, true, true, IR(160, 3), IR(48824, 41), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetIpeChromaModeINTEL, true, true, IR(160, 3), IR(48865, 36), IR(0, 0), IR(314, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetPackedSkcLumaCountThresholdINTEL, true, true, IR(160, 3), IR(48901, 50), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetPackedSkcLumaSumThresholdINTEL, true, true, IR(160, 3), IR(48951, 48), IR(0, 0), IR(312, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupAvcSicGetInterRawSadsINTEL, true, true, IR(160, 3), IR(48999, 35), IR(0, 0), IR(311, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpVariableLengthArrayINTEL, true, true, IR(160, 3), IR(14733, 25), IR(0, 0), IR(316, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpSaveMemoryINTEL, true, true, IR(39, 2), IR(49034, 16), IR(0, 0), IR(316, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpRestoreMemoryINTEL, false, false, IR(10, 1), IR(49050, 19), IR(0, 0), IR(316, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpArbitraryFloatSinCosPiALTERA, true, true, IR(718, 8), IR(49069, 29), IR(193, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCastALTERA, true, true, IR(718, 8), IR(49126, 25), IR(194, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCastFromIntALTERA, true, true, IR(718, 8), IR(49175, 32), IR(195, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCastToIntALTERA, true, true, IR(718, 8), IR(49238, 30), IR(196, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatAddALTERA, true, true, IR(726, 10), IR(49297, 24), IR(197, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatSubALTERA, true, true, IR(726, 10), IR(49344, 24), IR(198, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatMulALTERA, true, true, IR(726, 10), IR(49391, 24), IR(199, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatDivALTERA, true, true, IR(726, 10), IR(49438, 24), IR(200, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatGTALTERA, true, true, IR(736, 6), IR(49485, 23), IR(201, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatGEALTERA, true, true, IR(736, 6), IR(49530, 23), IR(202, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLTALTERA, true, true, IR(736, 6), IR(49575, 23), IR(203, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLEALTERA, true, true, IR(736, 6), IR(49620, 23), IR(204, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatEQALTERA, true, true, IR(736, 6), IR(49665, 23), IR(205, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatRecipALTERA, true, true, IR(718, 8), IR(49710, 26), IR(206, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatRSqrtALTERA, true, true, IR(718, 8), IR(49761, 26), IR(207, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCbrtALTERA, true, true, IR(718, 8), IR(49812, 25), IR(208, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatHypotALTERA, true, true, IR(726, 10), IR(49861, 26), IR(209, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatSqrtALTERA, true, true, IR(718, 8), IR(49912, 25), IR(210, 1), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLogINTEL, true, true, IR(718, 8), IR(49961, 23), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLog2INTEL, true, true, IR(718, 8), IR(49984, 24), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLog10INTEL, true, true, IR(718, 8), IR(50008, 25), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatLog1pINTEL, true, true, IR(718, 8), IR(50033, 25), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatExpINTEL, true, true, IR(718, 8), IR(50058, 23), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatExp2INTEL, true, true, IR(718, 8), IR(50081, 24), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatExp10INTEL, true, true, IR(718, 8), IR(50105, 25), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatExpm1INTEL, true, true, IR(718, 8), IR(50130, 25), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatSinINTEL, true, true, IR(718, 8), IR(50155, 23), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCosINTEL, true, true, IR(718, 8), IR(50178, 23), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatSinCosINTEL, true, true, IR(718, 8), IR(50201, 26), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatSinPiINTEL, true, true, IR(718, 8), IR(50227, 25), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatCosPiINTEL, true, true, IR(718, 8), IR(50252, 25), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatASinINTEL, true, true, IR(718, 8), IR(50277, 24), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatASinPiINTEL, true, true, IR(718, 8), IR(50301, 26), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatACosINTEL, true, true, IR(718, 8), IR(50327, 24), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatACosPiINTEL, true, true, IR(718, 8), IR(50351, 26), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatATanINTEL, true, true, IR(718, 8), IR(50377, 24), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatATanPiINTEL, true, true, IR(718, 8), IR(50401, 26), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatATan2INTEL, true, true, IR(726, 10), IR(50427, 25), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatPowINTEL, true, true, IR(726, 10), IR(50452, 23), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatPowRINTEL, true, true, IR(726, 10), IR(50475, 24), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpArbitraryFloatPowNINTEL, true, true, IR(726, 10), IR(50499, 24), IR(0, 0), IR(317, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpLoopControlINTEL, false, false, IR(18, 1), IR(50523, 17), IR(0, 0), IR(318, 1), IR(130, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpAliasDomainDeclINTEL, true, false, IR(68, 1), IR(50540, 21), IR(0, 0), IR(150, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpAliasScopeDeclINTEL, true, false, IR(87, 2), IR(50561, 20), IR(0, 0), IR(150, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpAliasScopeListDeclINTEL, true, false, IR(92, 2), IR(50581, 24), IR(0, 0), IR(150, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kAnnotation},
  {spv::Op::OpFixedSqrtALTERA, true, true, IR(718, 8), IR(50605, 16), IR(211, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedRecipALTERA, true, true, IR(718, 8), IR(50636, 17), IR(212, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedRsqrtALTERA, true, true, IR(718, 8), IR(50669, 17), IR(213, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedSinALTERA, true, true, IR(718, 8), IR(50702, 15), IR(214, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedCosALTERA, true, true, IR(718, 8), IR(50731, 15), IR(215, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedSinCosALTERA, true, true, IR(718, 8), IR(50760, 18), IR(216, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedSinPiALTERA, true, true, IR(718, 8), IR(50795, 17), IR(217, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedCosPiALTERA, true, true, IR(718, 8), IR(50828, 17), IR(218, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedSinCosPiALTERA, true, true, IR(718, 8), IR(50861, 20), IR(219, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedLogALTERA, true, true, IR(718, 8), IR(50900, 15), IR(220, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFixedExpALTERA, true, true, IR(718, 8), IR(50929, 15), IR(221, 1), IR(212, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpPtrCastToCrossWorkgroupALTERA, true, true, IR(160, 3), IR(50958, 30), IR(222, 1), IR(222, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpCrossWorkgroupCastToPtrALTERA, true, true, IR(160, 3), IR(51017, 30), IR(223, 1), IR(222, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpReadPipeBlockingALTERA, false, false, IR(296, 4), IR(51076, 23), IR(224, 1), IR(319, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpWritePipeBlockingALTERA, false, false, IR(296, 4), IR(51121, 24), IR(225, 1), IR(319, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpFPGARegALTERA, true, true, IR(160, 3), IR(15691, 14), IR(66, 1), IR(320, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpRayQueryGetRayTMinKHR, true, true, IR(160, 3), IR(51168, 22), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetRayFlagsKHR, true, true, IR(160, 3), IR(51190, 23), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionTKHR, true, true, IR(172, 4), IR(51213, 28), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceCustomIndexKHR, true, true, IR(172, 4), IR(51241, 46), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceIdKHR, true, true, IR(172, 4), IR(51287, 37), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionInstanceShaderBindingTableRecordOffsetKHR, true, true, IR(172, 4), IR(51324, 65), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionGeometryIndexKHR, true, true, IR(172, 4), IR(51389, 40), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionPrimitiveIndexKHR, true, true, IR(172, 4), IR(51429, 41), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionBarycentricsKHR, true, true, IR(172, 4), IR(51470, 39), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionFrontFaceKHR, true, true, IR(172, 4), IR(51509, 36), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionCandidateAABBOpaqueKHR, true, true, IR(160, 3), IR(51545, 46), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionObjectRayDirectionKHR, true, true, IR(172, 4), IR(51591, 45), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionObjectRayOriginKHR, true, true, IR(172, 4), IR(51636, 42), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetWorldRayDirectionKHR, true, true, IR(160, 3), IR(51678, 32), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetWorldRayOriginKHR, true, true, IR(160, 3), IR(51710, 29), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionObjectToWorldKHR, true, true, IR(172, 4), IR(51739, 40), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpRayQueryGetIntersectionWorldToObjectKHR, true, true, IR(172, 4), IR(51779, 40), IR(0, 0), IR(97, 1), IR(49, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpAtomicFAddEXT, true, true, IR(235, 6), IR(51819, 14), IR(0, 0), IR(321, 4), IR(167, 1), 0xffffffffu, 0xffffffffu, PrintingClass::kAtomic},
  {spv::Op::OpTypeBufferSurfaceINTEL, true, false, IR(100, 2), IR(51833, 23), IR(0, 0), IR(142, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpTypeStructContinuedINTEL, false, false, IR(742, 1), IR(51856, 25), IR(0, 0), IR(325, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kType_Declaration},
  {spv::Op::OpConstantCompositeContinuedINTEL, false, false, IR(742, 1), IR(51881, 32), IR(0, 0), IR(325, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantCompositeContinuedINTEL, false, false, IR(742, 1), IR(51913, 36), IR(0, 0), IR(325, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpCompositeConstructContinuedINTEL, false, false, IR(742, 1), IR(51949, 33), IR(0, 0), IR(325, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpConvertFToBF16INTEL, true, true, IR(160, 3), IR(51982, 20), IR(0, 0), IR(326, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpConvertBF16ToFINTEL, true, true, IR(160, 3), IR(52002, 20), IR(0, 0), IR(326, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpControlBarrierArriveEXT, false, false, IR(221, 3), IR(52022, 24), IR(226, 1), IR(327, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpControlBarrierWaitEXT, false, false, IR(221, 3), IR(52072, 22), IR(227, 1), IR(327, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kBarrier},
  {spv::Op::OpArithmeticFenceEXT, true, true, IR(160, 3), IR(16202, 19), IR(0, 0), IR(328, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpTaskSequenceCreateALTERA, true, true, IR(743, 7), IR(52118, 25), IR(228, 1), IR(329, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTaskSequenceAsyncALTERA, false, false, IR(168, 2), IR(52167, 24), IR(229, 1), IR(329, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTaskSequenceGetALTERA, true, true, IR(160, 3), IR(52214, 22), IR(230, 1), IR(329, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTaskSequenceReleaseALTERA, false, false, IR(10, 1), IR(52257, 26), IR(231, 1), IR(329, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpTypeTaskSequenceALTERA, true, false, IR(68, 1), IR(52308, 23), IR(232, 1), IR(329, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::k_exclude},
  {spv::Op::OpSubgroupBitcastShuffleINTEL, true, true, IR(160, 3), IR(16568, 28), IR(0, 0), IR(330, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpStochasticRoundFToFINTEL, true, true, IR(750, 5), IR(52353, 25), IR(0, 0), IR(331, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpClampStochasticRoundFToSINTEL, true, true, IR(750, 5), IR(52378, 30), IR(0, 0), IR(332, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpSubgroupBlockPrefetchINTEL, false, false, IR(139, 3), IR(52408, 27), IR(0, 0), IR(333, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroup2DBlockLoadINTEL, false, false, IR(755, 10), IR(52435, 25), IR(0, 0), IR(115, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroup2DBlockLoadTransformINTEL, false, false, IR(755, 10), IR(52460, 34), IR(0, 0), IR(334, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroup2DBlockLoadTransposeINTEL, false, false, IR(755, 10), IR(52494, 34), IR(0, 0), IR(335, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroup2DBlockPrefetchINTEL, false, false, IR(765, 9), IR(52528, 29), IR(0, 0), IR(115, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroup2DBlockStoreINTEL, false, false, IR(755, 10), IR(52557, 26), IR(0, 0), IR(115, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpSubgroupMatrixMultiplyAccumulateINTEL, true, true, IR(774, 7), IR(16781, 38), IR(0, 0), IR(336, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpBitwiseFunctionINTEL, true, true, IR(215, 6), IR(52645, 21), IR(0, 0), IR(337, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kBit},
  {spv::Op::OpUntypedVariableLengthArrayINTEL, true, true, IR(172, 4), IR(16847, 32), IR(0, 0), IR(338, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpConditionalExtensionINTEL, false, false, IR(45, 2), IR(52666, 26), IR(0, 0), IR(118, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kExtension},
  {spv::Op::OpConditionalEntryPointINTEL, false, false, IR(781, 5), IR(52692, 27), IR(0, 0), IR(118, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpConditionalCapabilityINTEL, false, false, IR(786, 2), IR(52719, 27), IR(0, 0), IR(118, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMode_Setting},
  {spv::Op::OpSpecConstantTargetINTEL, true, true, IR(788, 4), IR(52746, 24), IR(0, 0), IR(339, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantArchitectureINTEL, true, true, IR(792, 6), IR(52770, 30), IR(0, 0), IR(339, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpSpecConstantCapabilitiesINTEL, true, true, IR(798, 3), IR(52837, 30), IR(0, 0), IR(339, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConstant_Creation},
  {spv::Op::OpConditionalCopyObjectINTEL, true, true, IR(107, 3), IR(52867, 27), IR(0, 0), IR(118, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kComposite},
  {spv::Op::OpPredicatedLoadINTEL, true, true, IR(636, 6), IR(52894, 20), IR(0, 0), IR(340, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpPredicatedStoreINTEL, false, false, IR(589, 4), IR(52914, 21), IR(0, 0), IR(340, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpPauseINTEL, false, false, IR(10, 1), IR(17091, 11), IR(0, 0), IR(341, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMiscellaneous},
  {spv::Op::OpGroupIMulKHR, true, true, IR(283, 5), IR(52935, 13), IR(0, 0), IR(342, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupFMulKHR, true, true, IR(283, 5), IR(52948, 13), IR(0, 0), IR(342, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupBitwiseAndKHR, true, true, IR(283, 5), IR(52961, 19), IR(0, 0), IR(342, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupBitwiseOrKHR, true, true, IR(283, 5), IR(52980, 18), IR(0, 0), IR(342, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupBitwiseXorKHR, true, true, IR(283, 5), IR(52998, 19), IR(0, 0), IR(342, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupLogicalAndKHR, true, true, IR(283, 5), IR(53017, 19), IR(0, 0), IR(342, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupLogicalOrKHR, true, true, IR(283, 5), IR(53036, 18), IR(0, 0), IR(342, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpGroupLogicalXorKHR, true, true, IR(283, 5), IR(53054, 19), IR(0, 0), IR(342, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kGroup},
  {spv::Op::OpClampConvertFToSINTEL, true, true, IR(160, 3), IR(53073, 22), IR(0, 0), IR(332, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpRoundFToTF32INTEL, true, true, IR(160, 3), IR(53095, 18), IR(0, 0), IR(343, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kConversion},
  {spv::Op::OpMaskedGatherINTEL, true, true, IR(801, 6), IR(53113, 18), IR(0, 0), IR(344, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpMaskedScatterINTEL, false, false, IR(807, 4), IR(53131, 19), IR(0, 0), IR(344, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kMemory},
  {spv::Op::OpConvertHandleToImageINTEL, true, true, IR(160, 3), IR(53150, 26), IR(0, 0), IR(345, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpConvertHandleToSamplerINTEL, true, true, IR(160, 3), IR(53176, 28), IR(0, 0), IR(345, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpConvertHandleToSampledImageINTEL, true, true, IR(160, 3), IR(53204, 33), IR(0, 0), IR(345, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kImage},
  {spv::Op::OpFDot2MixAcc32VALVE, true, true, IR(130, 5), IR(53237, 19), IR(0, 0), IR(346, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFDot2MixAcc16VALVE, true, true, IR(130, 5), IR(53256, 19), IR(0, 0), IR(348, 2), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
  {spv::Op::OpFDot4MixAcc32VALVE, true, true, IR(130, 5), IR(53275, 19), IR(0, 0), IR(350, 1), IR(0, 0), 0xffffffffu, 0xffffffffu, PrintingClass::kReserved},
}};

// Opcode strings (without the 'Op' prefix) and opcode values, ordered by name.
// The fields in order are:
//   name, either the primary name or an alias, indexing into kStrings
//   index into kInstructionDesc
static const std::array<NameIndex, 949> kInstructionNames{{
  {IR(11962, 9), 441}, // 0 AbortKHR
  {IR(43472, 13), 613}, // 1 AbsISubINTEL
  {IR(43485, 13), 614}, // 2 AbsUSubINTEL
  {IR(31603, 12), 58}, // 3 AccessChain
  {IR(50540, 21), 799}, // 4 AliasDomainDeclINTEL
  {IR(50561, 20), 800}, // 5 AliasScopeDeclINTEL
  {IR(50581, 24), 801}, // 6 AliasScopeListDeclINTEL
  {IR(32900, 4), 143}, // 7 All
  {IR(38295, 25), 429}, // 8 AllocateNodePayloadsAMDX
  {IR(32896, 4), 142}, // 9 Any
  {IR(50327, 24), 790}, // 10 ArbitraryFloatACosINTEL
  {IR(50351, 26), 791}, // 11 ArbitraryFloatACosPiINTEL
  {IR(50277, 24), 788}, // 12 ArbitraryFloatASinINTEL
  {IR(50301, 26), 789}, // 13 ArbitraryFloatASinPiINTEL
  {IR(50427, 25), 794}, // 14 ArbitraryFloatATan2INTEL
  {IR(50377, 24), 792}, // 15 ArbitraryFloatATanINTEL
  {IR(50401, 26), 793}, // 16 ArbitraryFloatATanPiINTEL
  {IR(49297, 24), 761}, // 17 ArbitraryFloatAddALTERA
  {IR(49321, 23), 761}, // 18 ArbitraryFloatAddINTEL
  {IR(49126, 25), 758}, // 19 ArbitraryFloatCastALTERA
  {IR(49175, 32), 759}, // 20 ArbitraryFloatCastFromIntALTERA
  {IR(49207, 31), 759}, // 21 ArbitraryFloatCastFromIntINTEL
  {IR(49151, 24), 758}, // 22 ArbitraryFloatCastINTEL
  {IR(49238, 30), 760}, // 23 ArbitraryFloatCastToIntALTERA
  {IR(49268, 29), 760}, // 24 ArbitraryFloatCastToIntINTEL
  {IR(49812, 25), 772}, // 25 ArbitraryFloatCbrtALTERA
  {IR(49837, 24), 772}, // 26 ArbitraryFloatCbrtINTEL
  {IR(50178, 23), 784}, // 27 ArbitraryFloatCosINTEL
  {IR(50252, 25), 787}, // 28 ArbitraryFloatCosPiINTEL
  {IR(49438, 24), 764}, // 29 ArbitraryFloatDivALTERA
  {IR(49462, 23), 764}, // 30 ArbitraryFloatDivINTEL
  {IR(49665, 23), 769}, // 31 ArbitraryFloatEQALTERA
  {IR(49688, 22), 769}, // 32 ArbitraryFloatEQINTEL
  {IR(50105, 25), 781}, // 33 ArbitraryFloatExp10INTEL
  {IR(50081, 24), 780}, // 34 ArbitraryFloatExp2INTEL
  {IR(50058, 23), 779}, // 35 ArbitraryFloatExpINTEL
  {IR(50130, 25), 782}, // 36 ArbitraryFloatExpm1INTEL
  {IR(49530, 23), 766}, // 37 ArbitraryFloatGEALTERA
  {IR(49553, 22), 766}, // 38 ArbitraryFloatGEINTEL
  {IR(49485, 23), 765}, // 39 ArbitraryFloatGTALTERA
  {IR(49508, 22), 765}, // 40 ArbitraryFloatGTINTEL
  {IR(49861, 26), 773}, // 41 ArbitraryFloatHypotALTERA
  {IR(49887, 25), 773}, // 42 ArbitraryFloatHypotINTEL
  {IR(49620, 23), 768}, // 43 ArbitraryFloatLEALTERA
  {IR(49643, 22), 768}, // 44 ArbitraryFloatLEINTEL
  {IR(49575, 23), 767}, // 45 ArbitraryFloatLTALTERA
  {IR(49598, 22), 767}, // 46 ArbitraryFloatLTINTEL
  {IR(50008, 25), 777}, // 47 ArbitraryFloatLog10INTEL
  {IR(50033, 25), 778}, // 48 ArbitraryFloatLog1pINTEL
  {IR(49984, 24), 776}, // 49 ArbitraryFloatLog2INTEL
  {IR(49961, 23), 775}, // 50 ArbitraryFloatLogINTEL
  {IR(49391, 24), 763}, // 51 ArbitraryFloatMulALTERA
  {IR(49415, 23), 763}, // 52 ArbitraryFloatMulINTEL
  {IR(50452, 23), 795}, // 53 ArbitraryFloatPowINTEL
  {IR(50499, 24), 797}, // 54 ArbitraryFloatPowNINTEL
  {IR(50475, 24), 796}, // 55 ArbitraryFloatPowRINTEL
  {IR(49761, 26), 771}, // 56 ArbitraryFloatRSqrtALTERA
  {IR(49787, 25), 771}, // 57 ArbitraryFloatRSqrtINTEL
  {IR(49710, 26), 770}, // 58 ArbitraryFloatRecipALTERA
  {IR(49736, 25), 770}, // 59 ArbitraryFloatRecipINTEL
  {IR(50201, 26), 785}, // 60 ArbitraryFloatSinCosINTEL
  {IR(49069, 29), 757}, // 61 ArbitraryFloatSinCosPiALTERA
  {IR(49098, 28), 757}, // 62 ArbitraryFloatSinCosPiINTEL
  {IR(50155, 23), 783}, // 63 ArbitraryFloatSinINTEL
  {IR(50227, 25), 786}, // 64 ArbitraryFloatSinPiINTEL
  {IR(49912, 25), 774}, // 65 ArbitraryFloatSqrtALTERA
  {IR(49937, 24), 774}, // 66 ArbitraryFloatSqrtINTEL
  {IR(49344, 24), 762}, // 67 ArbitraryFloatSubALTERA
  {IR(49368, 23), 762}, // 68 ArbitraryFloatSubINTEL
  {IR(16202, 19), 845}, // 69 ArithmeticFenceEXT
  {IR(31650, 12), 61}, // 70 ArrayLength
  {IR(43719, 13), 629}, // 71 AsmCallINTEL
  {IR(14495, 9), 628}, // 72 AsmINTEL
  {IR(43704, 15), 627}, // 73 AsmTargetINTEL
  {IR(43760, 14), 632}, // 74 AssumeTrueKHR
  {IR(33922, 10), 220}, // 75 AtomicAnd
  {IR(33774, 22), 210}, // 76 AtomicCompareExchange
  {IR(33796, 26), 211}, // 77 AtomicCompareExchangeWeak
  {IR(33759, 15), 209}, // 78 AtomicExchange
  {IR(51819, 14), 835}, // 79 AtomicFAddEXT
  {IR(43746, 14), 631}, // 80 AtomicFMaxEXT
  {IR(43732, 14), 630}, // 81 AtomicFMinEXT
  {IR(35307, 16), 292}, // 82 AtomicFlagClear
  {IR(35286, 21), 291}, // 83 AtomicFlagTestAndSet
  {IR(33856, 11), 214}, // 84 AtomicIAdd
  {IR(33839, 17), 213}, // 85 AtomicIDecrement
  {IR(33822, 17), 212}, // 86 AtomicIIncrement
  {IR(33867, 11), 215}, // 87 AtomicISub
  {IR(33736, 11), 207}, // 88 AtomicLoad
  {IR(33932, 9), 221}, // 89 AtomicOr
  {IR(33900, 11), 218}, // 90 AtomicSMax
  {IR(33878, 11), 216}, // 91 AtomicSMin
  {IR(33747, 12), 208}, // 92 AtomicStore
  {IR(33911, 11), 219}, // 93 AtomicUMax
  {IR(33889, 11), 217}, // 94 AtomicUMin
  {IR(33941, 10), 222}, // 95 AtomicXor
  {IR(11625, 19), 413}, // 96 BFloat16MulAddQCOM
  {IR(41908, 28), 559}, // 97 BeginInvocationInterlockEXT
  {IR(37833, 17), 408}, // 98 BitCastArrayQCOM
  {IR(33520, 9), 191}, // 99 BitCount
  {IR(33460, 15), 187}, // 100 BitFieldInsert
  {IR(33475, 17), 188}, // 101 BitFieldSExtract
  {IR(33492, 17), 189}, // 102 BitFieldUExtract
  {IR(33509, 11), 190}, // 103 BitReverse
  {IR(32648, 8), 114}, // 104 Bitcast
  {IR(10852, 18), 358}, // 105 BitcastExtractEXT
  {IR(33445, 11), 185}, // 106 BitwiseAnd
  {IR(52645, 21), 861}, // 107 BitwiseFunctionINTEL
  {IR(33424, 10), 183}, // 108 BitwiseOr
  {IR(33434, 11), 184}, // 109 BitwiseXor
  {IR(34051, 7), 227}, // 110 Branch
  {IR(34058, 18), 228}, // 111 BranchConditional
  {IR(38556, 17), 440}, // 112 BufferPointerEXT
  {IR(34919, 13), 277}, // 113 BuildNDRange
  {IR(30664, 11), 15}, // 114 Capability
  {IR(34877, 26), 275}, // 115 CaptureEventProfilingInfo
  {IR(53073, 22), 881}, // 116 ClampConvertFToSINTEL
  {IR(52378, 30), 853}, // 117 ClampStochasticRoundFToSINTEL
  {IR(36383, 23), 344}, // 118 ColorAttachmentReadEXT
  {IR(34469, 15), 255}, // 119 CommitReadPipe
  {IR(34484, 16), 256}, // 120 CommitWritePipe
  {IR(31910, 19), 72}, // 121 CompositeConstruct
  {IR(51949, 33), 840}, // 122 CompositeConstructContinuedINTEL
  {IR(37966, 30), 414}, // 123 CompositeConstructCoopMatQCOM
  {IR(37541, 31), 396}, // 124 CompositeConstructReplicateEXT
  {IR(31929, 17), 73}, // 125 CompositeExtract
  {IR(37996, 28), 415}, // 126 CompositeExtractCoopMatQCOM
  {IR(31946, 16), 74}, // 127 CompositeInsert
  {IR(52719, 27), 865}, // 128 ConditionalCapabilityINTEL
  {IR(52867, 27), 869}, // 129 ConditionalCopyObjectINTEL
  {IR(52692, 27), 864}, // 130 ConditionalEntryPointINTEL
  {IR(52666, 26), 863}, // 131 ConditionalExtensionINTEL
  {IR(18759, 9), 39}, // 132 Constant
  {IR(31170, 18), 40}, // 133 ConstantComposite
  {IR(51881, 32), 838}, // 134 ConstantCompositeContinuedINTEL
  {IR(37477, 30), 394}, // 135 ConstantCompositeReplicateEXT
  {IR(11971, 16), 445}, // 136 ConstantDataKHR
  {IR(31118, 14), 38}, // 137 ConstantFalse
  {IR(43650, 29), 625}, // 138 ConstantFunctionPointerINTEL
  {IR(31282, 13), 42}, // 139 ConstantNull
  {IR(35362, 20), 296}, // 140 ConstantPipeStorage
  {IR(31266, 16), 41}, // 141 ConstantSampler
  {IR(38621, 18), 444}, // 142 ConstantSizeOfEXT
  {IR(38448, 19), 435}, // 143 ConstantStringAMDX
  {IR(31105, 13), 37}, // 144 ConstantTrue
  {IR(33707, 15), 205}, // 145 ControlBarrier
  {IR(52022, 24), 843}, // 146 ControlBarrierArriveEXT
  {IR(52046, 26), 843}, // 147 ControlBarrierArriveINTEL
  {IR(52072, 22), 844}, // 148 ControlBarrierWaitEXT
  {IR(52094, 24), 844}, // 149 ControlBarrierWaitINTEL
  {IR(52002, 20), 842}, // 150 ConvertBF16ToFINTEL
  {IR(51982, 20), 841}, // 151 ConvertFToBF16INTEL
  {IR(32454, 12), 100}, // 152 ConvertFToS
  {IR(32442, 12), 99}, // 153 ConvertFToU
  {IR(53150, 26), 885}, // 154 ConvertHandleToImageINTEL
  {IR(53204, 33), 887}, // 155 ConvertHandleToSampledImageINTEL
  {IR(53176, 28), 886}, // 156 ConvertHandleToSamplerINTEL
  {IR(42617, 18), 582}, // 157 ConvertImageToUNV
  {IR(32531, 14), 107}, // 158 ConvertPtrToU
  {IR(32466, 12), 101}, // 159 ConvertSToF
  {IR(42680, 25), 585}, // 160 ConvertSampledImageToUNV
  {IR(42635, 20), 583}, // 161 ConvertSamplerToUNV
  {IR(37055, 35), 380}, // 162 ConvertUToAccelerationStructureKHR
  {IR(32478, 12), 102}, // 163 ConvertUToF
  {IR(42579, 18), 580}, // 164 ConvertUToImageNV
  {IR(32575, 14), 110}, // 165 ConvertUToPtr
  {IR(42655, 25), 584}, // 166 ConvertUToSampledImageNV
  {IR(42597, 20), 581}, // 167 ConvertUToSamplerNV
  {IR(40143, 27), 497}, // 168 CooperativeMatrixConvertNV
  {IR(40112, 31), 497}, // 169 CooperativeMatrixConvertUseEXT
  {IR(14192, 34), 558}, // 170 CooperativeMatrixGetCoordinateEXT
  {IR(37450, 27), 393}, // 171 CooperativeMatrixLengthKHR
  {IR(41882, 26), 557}, // 172 CooperativeMatrixLengthNV
  {IR(37318, 25), 390}, // 173 CooperativeMatrixLoadKHR
  {IR(41807, 24), 554}, // 174 CooperativeMatrixLoadNV
  {IR(42133, 30), 562}, // 175 CooperativeMatrixLoadTensorNV
  {IR(37423, 27), 392}, // 176 CooperativeMatrixMulAddKHR
  {IR(41856, 26), 556}, // 177 CooperativeMatrixMulAddNV
  {IR(42194, 33), 564}, // 178 CooperativeMatrixPerElementOpEXT
  {IR(42227, 32), 564}, // 179 CooperativeMatrixPerElementOpNV
  {IR(42005, 27), 561}, // 180 CooperativeMatrixReduceEXT
  {IR(42032, 26), 561}, // 181 CooperativeMatrixReduceNV
  {IR(37343, 26), 391}, // 182 CooperativeMatrixStoreKHR
  {IR(41831, 25), 555}, // 183 CooperativeMatrixStoreNV
  {IR(42163, 31), 563}, // 184 CooperativeMatrixStoreTensorNV
  {IR(42550, 29), 579}, // 185 CooperativeMatrixTransposeNV
  {IR(40366, 24), 504}, // 186 CooperativeVectorLoadNV
  {IR(40080, 32), 496}, // 187 CooperativeVectorMatrixMulAddNV
  {IR(39970, 29), 493}, // 188 CooperativeVectorMatrixMulNV
  {IR(39999, 42), 494}, // 189 CooperativeVectorOuterProductAccumulateNV
  {IR(40041, 39), 495}, // 190 CooperativeVectorReduceSumAccumulateNV
  {IR(40390, 25), 505}, // 191 CooperativeVectorStoreNV
  {IR(36342, 12), 340}, // 192 CopyLogical
  {IR(31576, 11), 56}, // 193 CopyMemory
  {IR(31587, 16), 57}, // 194 CopyMemorySized
  {IR(31962, 11), 75}, // 195 CopyObject
  {IR(35382, 26), 297}, // 196 CreatePipeFromPipeStorage
  {IR(42295, 21), 567}, // 197 CreateTensorLayoutNV
  {IR(42415, 19), 572}, // 198 CreateTensorViewNV
  {IR(34829, 16), 272}, // 199 CreateUserEvent
  {IR(51017, 30), 814}, // 200 CrossWorkgroupCastToPtrALTERA
  {IR(51047, 29), 814}, // 201 CrossWorkgroupCastToPtrINTEL
  {IR(33529, 5), 192}, // 202 DPdx
  {IR(33575, 11), 198}, // 203 DPdxCoarse
  {IR(33546, 9), 195}, // 204 DPdxFine
  {IR(33534, 5), 193}, // 205 DPdy
  {IR(33586, 11), 199}, // 206 DPdyCoarse
  {IR(33555, 9), 196}, // 207 DPdyFine
  {IR(31736, 9), 64}, // 208 Decorate
  {IR(35559, 11), 305}, // 209 DecorateId
  {IR(43784, 15), 634}, // 210 DecorateString
  {IR(43799, 21), 634}, // 211 DecorateStringGOOGLE
  {IR(31760, 16), 66}, // 212 DecorationGroup
  {IR(13546, 25), 575}, // 213 DemoteToHelperInvocation
  {IR(13571, 28), 575}, // 214 DemoteToHelperInvocationEXT
  {IR(36406, 23), 345}, // 215 DepthAttachmentReadEXT
  {IR(32845, 4), 137}, // 216 Dot
  {IR(40170, 17), 498}, // 217 EmitMeshTasksEXT
  {IR(33634, 17), 203}, // 218 EmitStreamVertex
  {IR(33610, 11), 201}, // 219 EmitVertex
  {IR(41936, 26), 560}, // 220 EndInvocationInterlockEXT
  {IR(33621, 13), 202}, // 221 EndPrimitive
  {IR(33651, 19), 204}, // 222 EndStreamPrimitive
  {IR(34665, 14), 265}, // 223 EnqueueKernel
  {IR(34651, 14), 264}, // 224 EnqueueMarker
  {IR(38320, 24), 430}, // 225 EnqueueNodePayloadsAMDX
  {IR(30579, 11), 13}, // 226 EntryPoint
  {IR(37036, 19), 379}, // 227 ExecuteCallableKHR
  {IR(41518, 18), 544}, // 228 ExecuteCallableNV
  {IR(30622, 14), 14}, // 229 ExecutionMode
  {IR(35543, 16), 304}, // 230 ExecutionModeId
  {IR(43774, 10), 633}, // 231 ExpectKHR
  {IR(30433, 8), 11}, // 232 ExtInst
  {IR(30373, 14), 10}, // 233 ExtInstImport
  {IR(36973, 26), 376}, // 234 ExtInstWithForwardRefsKHR
  {IR(30363, 10), 9}, // 235 Extension
  {IR(38024, 20), 416}, // 236 ExtractSubArrayQCOM
  {IR(32677, 5), 118}, // 237 FAdd
  {IR(32508, 9), 105}, // 238 FConvert
  {IR(32712, 5), 125}, // 239 FDiv
  {IR(53256, 19), 889}, // 240 FDot2MixAcc16VALVE
  {IR(53237, 19), 888}, // 241 FDot2MixAcc32VALVE
  {IR(53275, 19), 890}, // 242 FDot4MixAcc32VALVE
  {IR(32737, 5), 130}, // 243 FMod
  {IR(32697, 5), 122}, // 244 FMul
  {IR(32664, 8), 116}, // 245 FNegate
  {IR(33174, 10), 168}, // 246 FOrdEqual
  {IR(33252, 16), 174}, // 247 FOrdGreaterThan
  {IR(33324, 21), 178}, // 248 FOrdGreaterThanEqual
  {IR(33224, 13), 172}, // 249 FOrdLessThan
  {IR(33286, 18), 176}, // 250 FOrdLessThanEqual
  {IR(33196, 13), 170}, // 251 FOrdNotEqual
  {IR(15691, 14), 817}, // 252 FPGARegALTERA
  {IR(15705, 13), 817}, // 253 FPGARegINTEL
  {IR(32732, 5), 129}, // 254 FRem
  {IR(32687, 5), 120}, // 255 FSub
  {IR(33184, 12), 169}, // 256 FUnordEqual
  {IR(33268, 18), 175}, // 257 FUnordGreaterThan
  {IR(33345, 23), 179}, // 258 FUnordGreaterThanEqual
  {IR(33237, 15), 173}, // 259 FUnordLessThan
  {IR(33304, 20), 177}, // 260 FUnordLessThanEqual
  {IR(33209, 15), 171}, // 261 FUnordNotEqual
  {IR(40328, 38), 503}, // 262 FetchMicroTriangleVertexBarycentricNV
  {IR(40293, 35), 502}, // 263 FetchMicroTriangleVertexPositionNV
  {IR(38369, 29), 432}, // 264 FinishWritingNodePayloadAMDX
  {IR(50731, 15), 806}, // 265 FixedCosALTERA
  {IR(50746, 14), 806}, // 266 FixedCosINTEL
  {IR(50828, 17), 809}, // 267 FixedCosPiALTERA
  {IR(50845, 16), 809}, // 268 FixedCosPiINTEL
  {IR(50929, 15), 812}, // 269 FixedExpALTERA
  {IR(50944, 14), 812}, // 270 FixedExpINTEL
  {IR(50900, 15), 811}, // 271 FixedLogALTERA
  {IR(50915, 14), 811}, // 272 FixedLogINTEL
  {IR(50636, 17), 803}, // 273 FixedRecipALTERA
  {IR(50653, 16), 803}, // 274 FixedRecipINTEL
  {IR(50669, 17), 804}, // 275 FixedRsqrtALTERA
  {IR(50686, 16), 804}, // 276 FixedRsqrtINTEL
  {IR(50702, 15), 805}, // 277 FixedSinALTERA
  {IR(50760, 18), 807}, // 278 FixedSinCosALTERA
  {IR(50778, 17), 807}, // 279 FixedSinCosINTEL
  {IR(50861, 20), 810}, // 280 FixedSinCosPiALTERA
  {IR(50881, 19), 810}, // 281 FixedSinCosPiINTEL
  {IR(50717, 14), 805}, // 282 FixedSinINTEL
  {IR(50795, 17), 808}, // 283 FixedSinPiALTERA
  {IR(50812, 16), 808}, // 284 FixedSinPiINTEL
  {IR(50605, 16), 802}, // 285 FixedSqrtALTERA
  {IR(50621, 15), 802}, // 286 FixedSqrtINTEL
  {IR(36890, 7), 370}, // 287 FmaKHR
  {IR(38265, 17), 427}, // 288 FragmentFetchAMD
  {IR(38244, 21), 426}, // 289 FragmentMaskFetchAMD
  {IR(38669, 10), 448}, // 290 FreezeKHR
  {IR(29412, 9), 48}, // 291 Function
  {IR(31485, 13), 51}, // 292 FunctionCall
  {IR(31473, 12), 50}, // 293 FunctionEnd
  {IR(31455, 18), 49}, // 294 FunctionParameter
  {IR(43679, 25), 626}, // 295 FunctionPointerCallINTEL
  {IR(33539, 7), 194}, // 296 Fwidth
  {IR(33597, 13), 200}, // 297 FwidthCoarse
  {IR(33564, 11), 197}, // 298 FwidthFine
  {IR(32606, 17), 112}, // 299 GenericCastToPtr
  {IR(32623, 25), 113}, // 300 GenericCastToPtrExplicit
  {IR(31662, 23), 62}, // 301 GenericPtrMemSemantics
  {IR(34903, 16), 276}, // 302 GetDefaultQueue
  {IR(38679, 34), 449}, // 303 GetInstanceCustomIndexAtLevelAMDX
  {IR(38713, 25), 450}, // 304 GetInstanceIdAtLevelAMDX
  {IR(35408, 35), 298}, // 305 GetKernelLocalSizeForSubgroupCount
  {IR(35443, 25), 299}, // 306 GetKernelMaxNumSubgroups
  {IR(34709, 32), 267}, // 307 GetKernelNDrangeMaxSubGroupSize
  {IR(34679, 30), 266}, // 308 GetKernelNDrangeSubGroupCount
  {IR(34764, 40), 269}, // 309 GetKernelPreferredWorkGroupSizeMultiple
  {IR(34741, 23), 268}, // 310 GetKernelWorkGroupSize
  {IR(34535, 18), 259}, // 311 GetMaxPipePackets
  {IR(34517, 18), 258}, // 312 GetNumPipePackets
  {IR(38738, 28), 451}, // 313 GetObjectToWorldAtLevelAMDX
  {IR(38766, 28), 452}, // 314 GetWorldToObjectAtLevelAMDX
  {IR(10705, 9), 353}, // 315 GraphARM
  {IR(36558, 17), 351}, // 316 GraphConstantARM
  {IR(36626, 12), 356}, // 317 GraphEndARM
  {IR(36575, 19), 352}, // 318 GraphEntryPointARM
  {IR(36594, 14), 354}, // 319 GraphInputARM
  {IR(36608, 18), 355}, // 320 GraphSetOutputARM
  {IR(34222, 9), 238}, // 321 GroupAll
  {IR(34231, 9), 239}, // 322 GroupAny
  {IR(34191, 15), 236}, // 323 GroupAsyncCopy
  {IR(52961, 19), 875}, // 324 GroupBitwiseAndKHR
  {IR(52980, 18), 876}, // 325 GroupBitwiseOrKHR
  {IR(52998, 19), 877}, // 326 GroupBitwiseXorKHR
  {IR(34240, 15), 240}, // 327 GroupBroadcast
  {IR(34610, 20), 262}, // 328 GroupCommitReadPipe
  {IR(34630, 21), 263}, // 329 GroupCommitWritePipe
  {IR(31776, 14), 67}, // 330 GroupDecorate
  {IR(34298, 10), 242}, // 331 GroupFAdd
  {IR(38083, 23), 419}, // 332 GroupFAddNonUniformAMD
  {IR(34338, 10), 246}, // 333 GroupFMax
  {IR(38175, 23), 423}, // 334 GroupFMaxNonUniformAMD
  {IR(34308, 10), 243}, // 335 GroupFMin
  {IR(38106, 23), 420}, // 336 GroupFMinNonUniformAMD
  {IR(52948, 13), 874}, // 337 GroupFMulKHR
  {IR(34288, 10), 241}, // 338 GroupIAdd
  {IR(38060, 23), 418}, // 339 GroupIAddNonUniformAMD
  {IR(52935, 13), 873}, // 340 GroupIMulKHR
  {IR(53017, 19), 878}, // 341 GroupLogicalAndKHR
  {IR(53036, 18), 879}, // 342 GroupLogicalOrKHR
  {IR(53054, 19), 880}, // 343 GroupLogicalXorKHR
  {IR(31835, 20), 68}, // 344 GroupMemberDecorate
  {IR(35591, 19), 307}, // 345 GroupNonUniformAll
  {IR(35629, 24), 309}, // 346 GroupNonUniformAllEqual
  {IR(35610, 19), 308}, // 347 GroupNonUniformAny
  {IR(7132, 22), 312}, // 348 GroupNonUniformBallot
  {IR(35769, 30), 315}, // 349 GroupNonUniformBallotBitCount
  {IR(35737, 32), 314}, // 350 GroupNonUniformBallotBitExtract
  {IR(35799, 29), 316}, // 351 GroupNonUniformBallotFindLSB
  {IR(35828, 29), 317}, // 352 GroupNonUniformBallotFindMSB
  {IR(36135, 26), 332}, // 353 GroupNonUniformBitwiseAnd
  {IR(36161, 25), 333}, // 354 GroupNonUniformBitwiseOr
  {IR(36186, 26), 334}, // 355 GroupNonUniformBitwiseXor
  {IR(35653, 25), 310}, // 356 GroupNonUniformBroadcast
  {IR(35678, 30), 311}, // 357 GroupNonUniformBroadcastFirst
  {IR(35570, 21), 306}, // 358 GroupNonUniformElect
  {IR(35955, 20), 323}, // 359 GroupNonUniformFAdd
  {IR(36115, 20), 331}, // 360 GroupNonUniformFMax
  {IR(36055, 20), 328}, // 361 GroupNonUniformFMin
  {IR(35995, 20), 325}, // 362 GroupNonUniformFMul
  {IR(35935, 20), 322}, // 363 GroupNonUniformIAdd
  {IR(35975, 20), 324}, // 364 GroupNonUniformIMul
  {IR(35708, 29), 313}, // 365 GroupNonUniformInverseBallot
  {IR(36212, 26), 335}, // 366 GroupNonUniformLogicalAnd
  {IR(36238, 25), 336}, // 367 GroupNonUniformLogicalOr
  {IR(36263, 26), 337}, // 368 GroupNonUniformLogicalXor
  {IR(40205, 28), 500}, // 369 GroupNonUniformPartitionEXT
  {IR(40233, 27), 500}, // 370 GroupNonUniformPartitionNV
  {IR(38490, 26), 437}, // 371 GroupNonUniformQuadAllKHR
  {IR(38516, 26), 438}, // 372 GroupNonUniformQuadAnyKHR
  {IR(36289, 29), 338}, // 373 GroupNonUniformQuadBroadcast
  {IR(36318, 24), 339}, // 374 GroupNonUniformQuadSwap
  {IR(15930, 25), 374}, // 375 GroupNonUniformRotateKHR
  {IR(36075, 20), 329}, // 376 GroupNonUniformSMax
  {IR(36015, 20), 326}, // 377 GroupNonUniformSMin
  {IR(10414, 23), 318}, // 378 GroupNonUniformShuffle
  {IR(35908, 27), 321}, // 379 GroupNonUniformShuffleDown
  {IR(35883, 25), 320}, // 380 GroupNonUniformShuffleUp
  {IR(35857, 26), 319}, // 381 GroupNonUniformShuffleXor
  {IR(36095, 20), 330}, // 382 GroupNonUniformUMax
  {IR(36035, 20), 327}, // 383 GroupNonUniformUMin
  {IR(34553, 28), 260}, // 384 GroupReserveReadPipePackets
  {IR(34581, 29), 261}, // 385 GroupReserveWritePipePackets
  {IR(34358, 10), 248}, // 386 GroupSMax
  {IR(38221, 23), 425}, // 387 GroupSMaxNonUniformAMD
  {IR(34328, 10), 245}, // 388 GroupSMin
  {IR(38152, 23), 422}, // 389 GroupSMinNonUniformAMD
  {IR(34348, 10), 247}, // 390 GroupUMax
  {IR(38198, 23), 424}, // 391 GroupUMaxNonUniformAMD
  {IR(34318, 10), 244}, // 392 GroupUMin
  {IR(38129, 23), 421}, // 393 GroupUMinNonUniformAMD
  {IR(34206, 16), 237}, // 394 GroupWaitEvents
  {IR(40862, 26), 521}, // 395 HitObjectExecuteShaderEXT
  {IR(39465, 25), 473}, // 396 HitObjectExecuteShaderNV
  {IR(40915, 26), 523}, // 397 HitObjectGetAttributesEXT
  {IR(39516, 25), 475}, // 398 HitObjectGetAttributesNV
  {IR(41594, 24), 546}, // 399 HitObjectGetClusterIdNV
  {IR(40888, 27), 522}, // 400 HitObjectGetCurrentTimeEXT
  {IR(39490, 26), 474}, // 401 HitObjectGetCurrentTimeNV
  {IR(40994, 29), 526}, // 402 HitObjectGetGeometryIndexEXT
  {IR(39592, 28), 478}, // 403 HitObjectGetGeometryIndexNV
  {IR(40941, 23), 524}, // 404 HitObjectGetHitKindEXT
  {IR(39541, 22), 476}, // 405 HitObjectGetHitKindNV
  {IR(41049, 35), 528}, // 406 HitObjectGetInstanceCustomIndexEXT
  {IR(39645, 34), 480}, // 407 HitObjectGetInstanceCustomIndexNV
  {IR(41023, 26), 527}, // 408 HitObjectGetInstanceIdEXT
  {IR(39620, 25), 479}, // 409 HitObjectGetInstanceIdNV
  {IR(40495, 51), 509}, // 410 HitObjectGetIntersectionTriangleVertexPositionsEXT
  {IR(43046, 27), 595}, // 411 HitObjectGetLSSPositionsNV
  {IR(43073, 23), 596}, // 412 HitObjectGetLSSRadiiNV
  {IR(41115, 34), 530}, // 413 HitObjectGetObjectRayDirectionEXT
  {IR(39177, 33), 463}, // 414 HitObjectGetObjectRayDirectionNV
  {IR(41084, 31), 529}, // 415 HitObjectGetObjectRayOriginEXT
  {IR(39210, 30), 464}, // 416 HitObjectGetObjectRayOriginNV
  {IR(41212, 29), 533}, // 417 HitObjectGetObjectToWorldEXT
  {IR(39149, 28), 462}, // 418 HitObjectGetObjectToWorldNV
  {IR(40964, 30), 525}, // 419 HitObjectGetPrimitiveIndexEXT
  {IR(39563, 29), 477}, // 420 HitObjectGetPrimitiveIndexNV
  {IR(40546, 24), 510}, // 421 HitObjectGetRayFlagsEXT
  {IR(41270, 23), 535}, // 422 HitObjectGetRayTMaxEXT
  {IR(39740, 22), 483}, // 423 HitObjectGetRayTMaxNV
  {IR(41618, 23), 547}, // 424 HitObjectGetRayTMinEXT
  {IR(39762, 22), 484}, // 425 HitObjectGetRayTMinNV
  {IR(41641, 45), 548}, // 426 HitObjectGetShaderBindingTableRecordIndexEXT
  {IR(39305, 44), 467}, // 427 HitObjectGetShaderBindingTableRecordIndexNV
  {IR(41686, 40), 549}, // 428 HitObjectGetShaderRecordBufferHandleEXT
  {IR(39266, 39), 466}, // 429 HitObjectGetShaderRecordBufferHandleNV
  {IR(42990, 29), 593}, // 430 HitObjectGetSpherePositionNV
  {IR(43019, 27), 594}, // 431 HitObjectGetSphereRadiusNV
  {IR(41149, 33), 531}, // 432 HitObjectGetWorldRayDirectionEXT
  {IR(39679, 32), 481}, // 433 HitObjectGetWorldRayDirectionNV
  {IR(41182, 30), 532}, // 434 HitObjectGetWorldRayOriginEXT
  {IR(39711, 29), 482}, // 435 HitObjectGetWorldRayOriginNV
  {IR(41241, 29), 534}, // 436 HitObjectGetWorldToObjectEXT
  {IR(39121, 28), 461}, // 437 HitObjectGetWorldToObjectNV
  {IR(41726, 20), 550}, // 438 HitObjectIsEmptyEXT
  {IR(39784, 19), 485}, // 439 HitObjectIsEmptyNV
  {IR(41746, 18), 551}, // 440 HitObjectIsHitEXT
  {IR(39803, 17), 486}, // 441 HitObjectIsHitNV
  {IR(43119, 20), 598}, // 442 HitObjectIsLSSHitNV
  {IR(41764, 19), 552}, // 443 HitObjectIsMissEXT
  {IR(39820, 18), 487}, // 444 HitObjectIsMissNV
  {IR(43096, 23), 597}, // 445 HitObjectIsSphereHitNV
  {IR(40838, 24), 520}, // 446 HitObjectRecordEmptyEXT
  {IR(39349, 23), 468}, // 447 HitObjectRecordEmptyNV
  {IR(40415, 28), 506}, // 448 HitObjectRecordFromQueryEXT
  {IR(39030, 27), 458}, // 449 HitObjectRecordHitMotionNV
  {IR(39392, 21), 470}, // 450 HitObjectRecordHitNV
  {IR(39057, 36), 459}, // 451 HitObjectRecordHitWithIndexMotionNV
  {IR(39413, 30), 471}, // 452 HitObjectRecordHitWithIndexNV
  {IR(40443, 23), 507}, // 453 HitObjectRecordMissEXT
  {IR(40466, 29), 508}, // 454 HitObjectRecordMissMotionEXT
  {IR(39093, 28), 460}, // 455 HitObjectRecordMissMotionNV
  {IR(39443, 22), 472}, // 456 HitObjectRecordMissNV
  {IR(40615, 33), 512}, // 457 HitObjectReorderExecuteShaderEXT
  {IR(40570, 45), 511}, // 458 HitObjectSetShaderBindingTableRecordIndexEXT
  {IR(40680, 38), 514}, // 459 HitObjectTraceMotionReorderExecuteEXT
  {IR(40790, 21), 518}, // 460 HitObjectTraceRayEXT
  {IR(40811, 27), 519}, // 461 HitObjectTraceRayMotionEXT
  {IR(39240, 26), 465}, // 462 HitObjectTraceRayMotionNV
  {IR(39372, 20), 469}, // 463 HitObjectTraceRayNV
  {IR(40648, 32), 513}, // 464 HitObjectTraceReorderExecuteEXT
  {IR(32672, 5), 117}, // 465 IAdd
  {IR(32849, 10), 138}, // 466 IAddCarry
  {IR(43498, 13), 615}, // 467 IAddSatINTEL
  {IR(43524, 14), 617}, // 468 IAverageINTEL
  {IR(43552, 21), 619}, // 469 IAverageRoundedINTEL
  {IR(33045, 7), 158}, // 470 IEqual
  {IR(32692, 5), 121}, // 471 IMul
  {IR(43620, 15), 623}, // 472 IMul32x16INTEL
  {IR(33052, 10), 159}, // 473 INotEqual
  {IR(32682, 5), 119}, // 474 ISub
  {IR(32859, 11), 139}, // 475 ISubBorrow
  {IR(43594, 13), 621}, // 476 ISubSatINTEL
  {IR(37090, 22), 381}, // 477 IgnoreIntersectionKHR
  {IR(41336, 21), 537}, // 478 IgnoreIntersectionNV
  {IR(29456, 6), 91}, // 479 Image
  {IR(37937, 29), 412}, // 480 ImageBlockMatchGatherSADQCOM
  {IR(37908, 29), 411}, // 481 ImageBlockMatchGatherSSDQCOM
  {IR(37810, 23), 407}, // 482 ImageBlockMatchSADQCOM
  {IR(37787, 23), 406}, // 483 ImageBlockMatchSSDQCOM
  {IR(37879, 29), 410}, // 484 ImageBlockMatchWindowSADQCOM
  {IR(37850, 29), 409}, // 485 ImageBlockMatchWindowSSDQCOM
  {IR(37768, 19), 405}, // 486 ImageBoxFilterQCOM
  {IR(32290, 16), 88}, // 487 ImageDrefGather
  {IR(32267, 11), 86}, // 488 ImageFetch
  {IR(32278, 12), 87}, // 489 ImageGather
  {IR(38044, 16), 417}, // 490 ImageGatherQCOM
  {IR(32327, 17), 92}, // 491 ImageQueryFormat
  {IR(32407, 17), 97}, // 492 ImageQueryLevels
  {IR(32393, 14), 96}, // 493 ImageQueryLod
  {IR(32344, 16), 93}, // 494 ImageQueryOrder
  {IR(32424, 18), 98}, // 495 ImageQuerySamples
  {IR(32378, 15), 95}, // 496 ImageQuerySize
  {IR(32360, 18), 94}, // 497 ImageQuerySizeLod
  {IR(32306, 10), 89}, // 498 ImageRead
  {IR(32124, 27), 81}, // 499 ImageSampleDrefExplicitLod
  {IR(32097, 27), 80}, // 500 ImageSampleDrefImplicitLod
  {IR(32074, 23), 79}, // 501 ImageSampleExplicitLod
  {IR(39907, 23), 491}, // 502 ImageSampleFootprintNV
  {IR(32028, 23), 78}, // 503 ImageSampleImplicitLod
  {IR(32236, 31), 85}, // 504 ImageSampleProjDrefExplicitLod
  {IR(32205, 31), 84}, // 505 ImageSampleProjDrefImplicitLod
  {IR(32178, 27), 83}, // 506 ImageSampleProjExplicitLod
  {IR(32151, 27), 82}, // 507 ImageSampleProjImplicitLod
  {IR(37744, 24), 404}, // 508 ImageSampleWeightedQCOM
  {IR(35231, 22), 288}, // 509 ImageSparseDrefGather
  {IR(35196, 17), 286}, // 510 ImageSparseFetch
  {IR(35213, 18), 287}, // 511 ImageSparseGather
  {IR(35323, 16), 293}, // 512 ImageSparseRead
  {IR(35023, 33), 281}, // 513 ImageSparseSampleDrefExplicitLod
  {IR(34990, 33), 280}, // 514 ImageSparseSampleDrefImplicitLod
  {IR(34961, 29), 279}, // 515 ImageSparseSampleExplicitLod
  {IR(34932, 29), 278}, // 516 ImageSparseSampleImplicitLod
  {IR(35159, 37), 285}, // 517 ImageSparseSampleProjDrefExplicitLod
  {IR(35122, 37), 284}, // 518 ImageSparseSampleProjDrefImplicitLod
  {IR(35089, 33), 283}, // 519 ImageSparseSampleProjExplicitLod
  {IR(35056, 33), 282}, // 520 ImageSparseSampleProjImplicitLod
  {IR(35253, 26), 289}, // 521 ImageSparseTexelsResident
  {IR(31507, 18), 53}, // 522 ImageTexelPointer
  {IR(32316, 11), 90}, // 523 ImageWrite
  {IR(31615, 20), 59}, // 524 InBoundsAccessChain
  {IR(31685, 23), 63}, // 525 InBoundsPtrAccessChain
  {IR(32916, 9), 146}, // 526 IsFinite
  {IR(42481, 22), 576}, // 527 IsHelperInvocationEXT
  {IR(32910, 6), 145}, // 528 IsInf
  {IR(32904, 6), 144}, // 529 IsNan
  {IR(38425, 23), 434}, // 530 IsNodePayloadValidAMDX
  {IR(32925, 9), 147}, // 531 IsNormal
  {IR(34845, 13), 273}, // 532 IsValidEvent
  {IR(34500, 17), 257}, // 533 IsValidReserveId
  {IR(34128, 5), 230}, // 534 Kill
  {IR(34045, 6), 226}, // 535 Label
  {IR(32945, 14), 149}, // 536 LessOrGreater
  {IR(34164, 14), 234}, // 537 LifetimeStart
  {IR(34178, 13), 235}, // 538 LifetimeStop
  {IR(30358, 5), 8}, // 539 Line
  {IR(31565, 5), 54}, // 540 Load
  {IR(33016, 11), 155}, // 541 LogicalAnd
  {IR(32977, 13), 152}, // 542 LogicalEqual
  {IR(33027, 11), 156}, // 543 LogicalNot
  {IR(32990, 16), 153}, // 544 LogicalNotEqual
  {IR(33006, 10), 154}, // 545 LogicalOr
  {IR(50523, 17), 798}, // 546 LoopControlINTEL
  {IR(33985, 10), 224}, // 547 LoopMerge
  {IR(53113, 18), 883}, // 548 MaskedGatherINTEL
  {IR(53131, 19), 884}, // 549 MaskedScatterINTEL
  {IR(32814, 18), 135}, // 550 MatrixTimesMatrix
  {IR(32760, 18), 132}, // 551 MatrixTimesScalar
  {IR(32796, 18), 134}, // 552 MatrixTimesVector
  {IR(31745, 15), 65}, // 553 MemberDecorate
  {IR(38601, 20), 443}, // 554 MemberDecorateIdEXT
  {IR(43820, 21), 635}, // 555 MemberDecorateString
  {IR(43841, 27), 635}, // 556 MemberDecorateStringGOOGLE
  {IR(30340, 11), 6}, // 557 MemberName
  {IR(33722, 14), 206}, // 558 MemoryBarrier
  {IR(30505, 12), 12}, // 559 MemoryModel
  {IR(35508, 19), 302}, // 560 MemoryNamedBarrier
  {IR(35527, 16), 303}, // 561 ModuleProcessed
  {IR(30335, 5), 5}, // 562 Name
  {IR(35485, 23), 301}, // 563 NamedBarrierInitialize
  {IR(35279, 7), 290}, // 564 NoLine
  {IR(38398, 27), 433}, // 565 NodePayloadArrayLengthAMDX
  {IR(30131, 4), 0}, // 566 Nop
  {IR(33456, 4), 186}, // 567 Not
  {IR(32959, 8), 150}, // 568 Ordered
  {IR(32832, 13), 136}, // 569 OuterProduct
  {IR(17091, 11), 872}, // 570 PauseINTEL
  {IR(33951, 4), 223}, // 571 Phi
  {IR(38659, 10), 447}, // 572 PoisonKHR
  {IR(52894, 20), 870}, // 573 PredicatedLoadINTEL
  {IR(52914, 21), 871}, // 574 PredicatedStoreINTEL
  {IR(31635, 15), 60}, // 575 PtrAccessChain
  {IR(50958, 30), 813}, // 576 PtrCastToCrossWorkgroupALTERA
  {IR(50988, 29), 813}, // 577 PtrCastToCrossWorkgroupINTEL
  {IR(32589, 17), 111}, // 578 PtrCastToGeneric
  {IR(36375, 8), 343}, // 579 PtrDiff
  {IR(36354, 9), 341}, // 580 PtrEqual
  {IR(36363, 12), 342}, // 581 PtrNotEqual
  {IR(32517, 14), 106}, // 582 QuantizeToF16
  {IR(42786, 17), 587}, // 583 RawAccessChainNV
  {IR(37663, 31), 401}, // 584 RayQueryConfirmIntersectionKHR
  {IR(37631, 32), 400}, // 585 RayQueryGenerateIntersectionKHR
  {IR(41571, 23), 545}, // 586 RayQueryGetClusterIdNV
  {IR(51470, 39), 826}, // 587 RayQueryGetIntersectionBarycentricsKHR
  {IR(51545, 46), 828}, // 588 RayQueryGetIntersectionCandidateAABBOpaqueKHR
  {IR(41536, 35), 545}, // 589 RayQueryGetIntersectionClusterIdNV
  {IR(51509, 36), 827}, // 590 RayQueryGetIntersectionFrontFaceKHR
  {IR(51389, 40), 824}, // 591 RayQueryGetIntersectionGeometryIndexKHR
  {IR(38835, 54), 454}, // 592 RayQueryGetIntersectionInstanceCustomIndexAtLevelAMDX
  {IR(51241, 46), 821}, // 593 RayQueryGetIntersectionInstanceCustomIndexKHR
  {IR(38889, 45), 455}, // 594 RayQueryGetIntersectionInstanceIdAtLevelAMDX
  {IR(51287, 37), 822}, // 595 RayQueryGetIntersectionInstanceIdKHR
  {IR(38794, 41), 453}, // 596 RayQueryGetIntersectionInstanceLevelAMDX
  {IR(51324, 65), 823}, // 597 RayQueryGetIntersectionInstanceShaderBindingTableRecordOffsetKHR
  {IR(42953, 37), 592}, // 598 RayQueryGetIntersectionLSSHitValueNV
  {IR(42881, 38), 590}, // 599 RayQueryGetIntersectionLSSPositionsNV
  {IR(42919, 34), 591}, // 600 RayQueryGetIntersectionLSSRadiiNV
  {IR(51591, 45), 829}, // 601 RayQueryGetIntersectionObjectRayDirectionKHR
  {IR(51636, 42), 830}, // 602 RayQueryGetIntersectionObjectRayOriginKHR
  {IR(38934, 48), 456}, // 603 RayQueryGetIntersectionObjectToWorldAtLevelAMDX
  {IR(51739, 40), 833}, // 604 RayQueryGetIntersectionObjectToWorldKHR
  {IR(51429, 41), 825}, // 605 RayQueryGetIntersectionPrimitiveIndexKHR
  {IR(42803, 40), 588}, // 606 RayQueryGetIntersectionSpherePositionNV
  {IR(42843, 38), 589}, // 607 RayQueryGetIntersectionSphereRadiusNV
  {IR(51213, 28), 820}, // 608 RayQueryGetIntersectionTKHR
  {IR(41411, 50), 542}, // 609 RayQueryGetIntersectionTriangleVertexPositionsKHR
  {IR(37713, 31), 403}, // 610 RayQueryGetIntersectionTypeKHR
  {IR(38982, 48), 457}, // 611 RayQueryGetIntersectionWorldToObjectAtLevelAMDX
  {IR(51779, 40), 834}, // 612 RayQueryGetIntersectionWorldToObjectKHR
  {IR(51190, 23), 819}, // 613 RayQueryGetRayFlagsKHR
  {IR(51168, 22), 818}, // 614 RayQueryGetRayTMinKHR
  {IR(51678, 32), 831}, // 615 RayQueryGetWorldRayDirectionKHR
  {IR(51710, 29), 832}, // 616 RayQueryGetWorldRayOriginKHR
  {IR(37588, 22), 398}, // 617 RayQueryInitializeKHR
  {IR(43161, 19), 600}, // 618 RayQueryIsLSSHitNV
  {IR(43139, 22), 599}, // 619 RayQueryIsSphereHitNV
  {IR(37694, 19), 402}, // 620 RayQueryProceedKHR
  {IR(37610, 21), 399}, // 621 RayQueryTerminateKHR
  {IR(38282, 13), 428}, // 622 ReadClockKHR
  {IR(34368, 9), 249}, // 623 ReadPipe
  {IR(51076, 23), 815}, // 624 ReadPipeBlockingALTERA
  {IR(51099, 22), 815}, // 625 ReadPipeBlockingINTEL
  {IR(34816, 13), 271}, // 626 ReleaseEvent
  {IR(40735, 25), 516}, // 627 ReorderThreadWithHintEXT
  {IR(39867, 24), 489}, // 628 ReorderThreadWithHintNV
  {IR(40760, 30), 517}, // 629 ReorderThreadWithHitObjectEXT
  {IR(39838, 29), 488}, // 630 ReorderThreadWithHitObjectNV
  {IR(41293, 22), 536}, // 631 ReportIntersectionKHR
  {IR(41315, 21), 536}, // 632 ReportIntersectionNV
  {IR(34422, 23), 253}, // 633 ReserveReadPipePackets
  {IR(34445, 24), 254}, // 634 ReserveWritePipePackets
  {IR(34387, 17), 251}, // 635 ReservedReadPipe
  {IR(34404, 18), 252}, // 636 ReservedWritePipe
  {IR(49050, 19), 756}, // 637 RestoreMemoryINTEL
  {IR(34804, 12), 270}, // 638 RetainEvent
  {IR(34133, 7), 231}, // 639 Return
  {IR(34140, 12), 232}, // 640 ReturnValue
  {IR(53095, 18), 882}, // 641 RoundFToTF32INTEL
  {IR(32499, 9), 104}, // 642 SConvert
  {IR(32707, 5), 124}, // 643 SDiv
  {IR(37175, 5), 383}, // 644 SDot
  {IR(37216, 11), 386}, // 645 SDotAccSat
  {IR(37227, 14), 386}, // 646 SDotAccSatKHR
  {IR(37180, 8), 383}, // 647 SDotKHR
  {IR(33075, 13), 161}, // 648 SGreaterThan
  {IR(33106, 18), 163}, // 649 SGreaterThanEqual
  {IR(33134, 10), 165}, // 650 SLessThan
  {IR(33159, 15), 167}, // 651 SLessThanEqual
  {IR(32727, 5), 128}, // 652 SMod
  {IR(32883, 13), 141}, // 653 SMulExtended
  {IR(32656, 8), 115}, // 654 SNegate
  {IR(32722, 5), 127}, // 655 SRem
  {IR(37201, 6), 385}, // 656 SUDot
  {IR(37266, 12), 388}, // 657 SUDotAccSat
  {IR(37278, 15), 388}, // 658 SUDotAccSatKHR
  {IR(37207, 9), 385}, // 659 SUDotKHR
  {IR(31983, 13), 77}, // 660 SampledImage
  {IR(42705, 29), 586}, // 661 SamplerImageAddressingModeNV
  {IR(32545, 15), 108}, // 662 SatConvertSToU
  {IR(32560, 15), 109}, // 663 SatConvertUToS
  {IR(49034, 16), 755}, // 664 SaveMemoryINTEL
  {IR(33038, 7), 157}, // 665 Select
  {IR(34030, 15), 225}, // 666 SelectionMerge
  {IR(40187, 18), 499}, // 667 SetMeshOutputsEXT
  {IR(34858, 19), 274}, // 668 SetUserEventStatus
  {IR(33407, 17), 182}, // 669 ShiftLeftLogical
  {IR(33386, 21), 181}, // 670 ShiftRightArithmetic
  {IR(33368, 18), 180}, // 671 ShiftRightLogical
  {IR(32934, 11), 148}, // 672 SignBitSet
  {IR(35339, 7), 294}, // 673 SizeOf
  {IR(30312, 7), 3}, // 674 Source
  {IR(30193, 16), 2}, // 675 SourceContinued
  {IR(30319, 16), 4}, // 676 SourceExtension
  {IR(31330, 13), 45}, // 677 SpecConstant
  {IR(52770, 30), 867}, // 678 SpecConstantArchitectureINTEL
  {IR(52837, 30), 868}, // 679 SpecConstantCapabilitiesINTEL
  {IR(31343, 22), 46}, // 680 SpecConstantComposite
  {IR(51913, 36), 839}, // 681 SpecConstantCompositeContinuedINTEL
  {IR(37507, 34), 395}, // 682 SpecConstantCompositeReplicateEXT
  {IR(38639, 20), 446}, // 683 SpecConstantDataKHR
  {IR(31312, 18), 44}, // 684 SpecConstantFalse
  {IR(31406, 15), 47}, // 685 SpecConstantOp
  {IR(38467, 23), 436}, // 686 SpecConstantStringAMDX
  {IR(52746, 24), 866}, // 687 SpecConstantTargetINTEL
  {IR(31295, 17), 43}, // 688 SpecConstantTrue
  {IR(36429, 25), 346}, // 689 StencilAttachmentReadEXT
  {IR(52353, 25), 852}, // 690 StochasticRoundFToFINTEL
  {IR(31570, 6), 55}, // 691 Store
  {IR(30351, 7), 7}, // 692 String
  {IR(52435, 25), 855}, // 693 Subgroup2DBlockLoadINTEL
  {IR(52460, 34), 856}, // 694 Subgroup2DBlockLoadTransformINTEL
  {IR(52494, 34), 857}, // 695 Subgroup2DBlockLoadTransposeINTEL
  {IR(52528, 29), 858}, // 696 Subgroup2DBlockPrefetchINTEL
  {IR(52557, 26), 859}, // 697 Subgroup2DBlockStoreINTEL
  {IR(36927, 20), 373}, // 698 SubgroupAllEqualKHR
  {IR(36897, 15), 371}, // 699 SubgroupAllKHR
  {IR(36912, 15), 372}, // 700 SubgroupAnyKHR
  {IR(47552, 30), 719}, // 701 SubgroupAvcBmeInitializeINTEL
  {IR(47522, 30), 718}, // 702 SubgroupAvcFmeInitializeINTEL
  {IR(45957, 35), 688}, // 703 SubgroupAvcImeAdjustRefOffsetINTEL
  {IR(45992, 39), 689}, // 704 SubgroupAvcImeConvertToMcePayloadINTEL
  {IR(46633, 38), 702}, // 705 SubgroupAvcImeConvertToMceResultINTEL
  {IR(46256, 45), 695}, // 706 SubgroupAvcImeEvaluateWithDualReferenceINTEL
  {IR(46356, 53), 697}, // 707 SubgroupAvcImeEvaluateWithDualReferenceStreaminINTEL
  {IR(46577, 56), 701}, // 708 SubgroupAvcImeEvaluateWithDualReferenceStreaminoutINTEL
  {IR(46465, 54), 699}, // 709 SubgroupAvcImeEvaluateWithDualReferenceStreamoutINTEL
  {IR(46209, 47), 694}, // 710 SubgroupAvcImeEvaluateWithSingleReferenceINTEL
  {IR(46301, 55), 696}, // 711 SubgroupAvcImeEvaluateWithSingleReferenceStreaminINTEL
  {IR(46519, 58), 700}, // 712 SubgroupAvcImeEvaluateWithSingleReferenceStreaminoutINTEL
  {IR(46409, 56), 698}, // 713 SubgroupAvcImeEvaluateWithSingleReferenceStreamoutINTEL
  {IR(47265, 36), 713}, // 714 SubgroupAvcImeGetBorderReachedINTEL
  {IR(46717, 44), 704}, // 715 SubgroupAvcImeGetDualReferenceStreaminINTEL
  {IR(46671, 46), 703}, // 716 SubgroupAvcImeGetSingleReferenceStreaminINTEL
  {IR(47132, 66), 711}, // 717 SubgroupAvcImeGetStreamoutDualReferenceMajorShapeDistortionsINTEL
  {IR(47064, 68), 710}, // 718 SubgroupAvcImeGetStreamoutDualReferenceMajorShapeMotionVectorsINTEL
  {IR(47198, 67), 712}, // 719 SubgroupAvcImeGetStreamoutDualReferenceMajorShapeReferenceIdsINTEL
  {IR(46927, 68), 708}, // 720 SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeDistortionsINTEL
  {IR(46857, 70), 707}, // 721 SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeMotionVectorsINTEL
  {IR(46995, 69), 709}, // 722 SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeReferenceIdsINTEL
  {IR(47301, 48), 714}, // 723 SubgroupAvcImeGetTruncatedSearchIndicationINTEL
  {IR(47349, 59), 715}, // 724 SubgroupAvcImeGetUnidirectionalEarlySearchTerminationINTEL
  {IR(47466, 56), 717}, // 725 SubgroupAvcImeGetWeightingPatternMinimumDistortionINTEL
  {IR(47408, 58), 716}, // 726 SubgroupAvcImeGetWeightingPatternMinimumMotionVectorINTEL
  {IR(45820, 30), 684}, // 727 SubgroupAvcImeInitializeINTEL
  {IR(45924, 33), 687}, // 728 SubgroupAvcImeRefWindowSizeINTEL
  {IR(45888, 36), 686}, // 729 SubgroupAvcImeSetDualReferenceINTEL
  {IR(46121, 54), 692}, // 730 SubgroupAvcImeSetEarlySearchTerminationThresholdINTEL
  {IR(46031, 43), 690}, // 731 SubgroupAvcImeSetMaxMotionVectorCountINTEL
  {IR(45850, 38), 685}, // 732 SubgroupAvcImeSetSingleReferenceINTEL
  {IR(46074, 47), 691}, // 733 SubgroupAvcImeSetUnidirectionalMixDisableINTEL
  {IR(46175, 34), 693}, // 734 SubgroupAvcImeSetWeightedSadINTEL
  {IR(46810, 47), 706}, // 735 SubgroupAvcImeStripDualReferenceStreamoutINTEL
  {IR(46761, 49), 705}, // 736 SubgroupAvcImeStripSingleReferenceStreamoutINTEL
  {IR(45210, 39), 669}, // 737 SubgroupAvcMceConvertToImePayloadINTEL
  {IR(45249, 38), 670}, // 738 SubgroupAvcMceConvertToImeResultINTEL
  {IR(45287, 39), 671}, // 739 SubgroupAvcMceConvertToRefPayloadINTEL
  {IR(45326, 38), 672}, // 740 SubgroupAvcMceConvertToRefResultINTEL
  {IR(45364, 39), 673}, // 741 SubgroupAvcMceConvertToSicPayloadINTEL
  {IR(45403, 38), 674}, // 742 SubgroupAvcMceConvertToSicResultINTEL
  {IR(45516, 43), 677}, // 743 SubgroupAvcMceGetBestInterDistortionsINTEL
  {IR(44648, 50), 658}, // 744 SubgroupAvcMceGetDefaultHighPenaltyCostTableINTEL
  {IR(44246, 60), 650}, // 745 SubgroupAvcMceGetDefaultInterBaseMultiReferencePenaltyINTEL
  {IR(44446, 51), 654}, // 746 SubgroupAvcMceGetDefaultInterDirectionPenaltyINTEL
  {IR(44592, 56), 657}, // 747 SubgroupAvcMceGetDefaultInterMotionVectorCostTableINTEL
  {IR(44359, 47), 652}, // 748 SubgroupAvcMceGetDefaultInterShapePenaltyINTEL
  {IR(44947, 56), 664}, // 749 SubgroupAvcMceGetDefaultIntraChromaModeBasePenaltyINTEL
  {IR(44846, 50), 662}, // 750 SubgroupAvcMceGetDefaultIntraLumaModePenaltyINTEL
  {IR(44541, 51), 656}, // 751 SubgroupAvcMceGetDefaultIntraLumaShapePenaltyINTEL
  {IR(44750, 49), 660}, // 752 SubgroupAvcMceGetDefaultLowPenaltyCostTableINTEL
  {IR(44698, 52), 659}, // 753 SubgroupAvcMceGetDefaultMediumPenaltyCostTableINTEL
  {IR(44896, 51), 663}, // 754 SubgroupAvcMceGetDefaultNonDcLumaIntraPenaltyINTEL
  {IR(45635, 38), 680}, // 755 SubgroupAvcMceGetInterDirectionsINTEL
  {IR(45477, 39), 676}, // 756 SubgroupAvcMceGetInterDistortionsINTEL
  {IR(45559, 38), 678}, // 757 SubgroupAvcMceGetInterMajorShapeINTEL
  {IR(45597, 38), 679}, // 758 SubgroupAvcMceGetInterMinorShapeINTEL
  {IR(45673, 45), 681}, // 759 SubgroupAvcMceGetInterMotionVectorCountINTEL
  {IR(45718, 40), 682}, // 760 SubgroupAvcMceGetInterReferenceIdsINTEL
  {IR(45758, 62), 683}, // 761 SubgroupAvcMceGetInterReferenceInterlacedFieldPolaritiesINTEL
  {IR(45441, 36), 675}, // 762 SubgroupAvcMceGetMotionVectorsINTEL
  {IR(45003, 33), 665}, // 763 SubgroupAvcMceSetAcOnlyHaarINTEL
  {IR(45149, 61), 668}, // 764 SubgroupAvcMceSetDualReferenceInterlacedFieldPolaritiesINTEL
  {IR(44306, 53), 651}, // 765 SubgroupAvcMceSetInterBaseMultiReferencePenaltyINTEL
  {IR(44497, 44), 655}, // 766 SubgroupAvcMceSetInterDirectionPenaltyINTEL
  {IR(44406, 40), 653}, // 767 SubgroupAvcMceSetInterShapePenaltyINTEL
  {IR(44799, 47), 661}, // 768 SubgroupAvcMceSetMotionVectorCostFunctionINTEL
  {IR(45088, 61), 667}, // 769 SubgroupAvcMceSetSingleReferenceInterlacedFieldPolarityINTEL
  {IR(45036, 52), 666}, // 770 SubgroupAvcMceSetSourceInterlacedFieldPolarityINTEL
  {IR(47582, 39), 720}, // 771 SubgroupAvcRefConvertToMcePayloadINTEL
  {IR(47904, 38), 727}, // 772 SubgroupAvcRefConvertToMceResultINTEL
  {IR(47757, 45), 724}, // 773 SubgroupAvcRefEvaluateWithDualReferenceINTEL
  {IR(47802, 46), 725}, // 774 SubgroupAvcRefEvaluateWithMultiReferenceINTEL
  {IR(47848, 56), 726}, // 775 SubgroupAvcRefEvaluateWithMultiReferenceInterlacedINTEL
  {IR(47710, 47), 723}, // 776 SubgroupAvcRefEvaluateWithSingleReferenceINTEL
  {IR(47621, 46), 721}, // 777 SubgroupAvcRefSetBidirectionalMixDisableINTEL
  {IR(47667, 43), 722}, // 778 SubgroupAvcRefSetBilinearFilterEnableINTEL
  {IR(48040, 42), 731}, // 779 SubgroupAvcSicConfigureIpeLumaChromaINTEL
  {IR(48004, 36), 730}, // 780 SubgroupAvcSicConfigureIpeLumaINTEL
  {IR(47972, 32), 729}, // 781 SubgroupAvcSicConfigureSkcINTEL
  {IR(48121, 39), 733}, // 782 SubgroupAvcSicConvertToMcePayloadINTEL
  {IR(48661, 38), 745}, // 783 SubgroupAvcSicConvertToMceResultINTEL
  {IR(48436, 31), 740}, // 784 SubgroupAvcSicEvaluateIpeINTEL
  {IR(48514, 45), 742}, // 785 SubgroupAvcSicEvaluateWithDualReferenceINTEL
  {IR(48559, 46), 743}, // 786 SubgroupAvcSicEvaluateWithMultiReferenceINTEL
  {IR(48605, 56), 744}, // 787 SubgroupAvcSicEvaluateWithMultiReferenceInterlacedINTEL
  {IR(48467, 47), 741}, // 788 SubgroupAvcSicEvaluateWithSingleReferenceINTEL
  {IR(48778, 46), 748}, // 789 SubgroupAvcSicGetBestIpeChromaDistortionINTEL
  {IR(48734, 44), 747}, // 790 SubgroupAvcSicGetBestIpeLumaDistortionINTEL
  {IR(48999, 35), 753}, // 791 SubgroupAvcSicGetInterRawSadsINTEL
  {IR(48865, 36), 750}, // 792 SubgroupAvcSicGetIpeChromaModeINTEL
  {IR(48699, 35), 746}, // 793 SubgroupAvcSicGetIpeLumaShapeINTEL
  {IR(48082, 39), 732}, // 794 SubgroupAvcSicGetMotionVectorMaskINTEL
  {IR(48824, 41), 749}, // 795 SubgroupAvcSicGetPackedIpeLumaModesINTEL
  {IR(48901, 50), 751}, // 796 SubgroupAvcSicGetPackedSkcLumaCountThresholdINTEL
  {IR(48951, 48), 752}, // 797 SubgroupAvcSicGetPackedSkcLumaSumThresholdINTEL
  {IR(47942, 30), 728}, // 798 SubgroupAvcSicInitializeINTEL
  {IR(48302, 43), 737}, // 799 SubgroupAvcSicSetBilinearFilterEnableINTEL
  {IR(48393, 43), 739}, // 800 SubgroupAvcSicSetBlockBasedRawSkipSadINTEL
  {IR(48252, 50), 736}, // 801 SubgroupAvcSicSetIntraChromaModeCostFunctionINTEL
  {IR(48204, 48), 735}, // 802 SubgroupAvcSicSetIntraLumaModeCostFunctionINTEL
  {IR(48160, 44), 734}, // 803 SubgroupAvcSicSetIntraLumaShapePenaltyINTEL
  {IR(48345, 48), 738}, // 804 SubgroupAvcSicSetSkcForwardTransformEnableINTEL
  {IR(6893, 18), 364}, // 805 SubgroupBallotKHR
  {IR(16568, 28), 851}, // 806 SubgroupBitcastShuffleINTEL
  {IR(52408, 27), 854}, // 807 SubgroupBlockPrefetchINTEL
  {IR(43252, 23), 605}, // 808 SubgroupBlockReadINTEL
  {IR(43275, 24), 606}, // 809 SubgroupBlockWriteINTEL
  {IR(36764, 27), 365}, // 810 SubgroupFirstInvocationKHR
  {IR(43299, 28), 607}, // 811 SubgroupImageBlockReadINTEL
  {IR(43327, 29), 608}, // 812 SubgroupImageBlockWriteINTEL
  {IR(43356, 33), 609}, // 813 SubgroupImageMediaBlockReadINTEL
  {IR(43389, 34), 610}, // 814 SubgroupImageMediaBlockWriteINTEL
  {IR(16781, 38), 860}, // 815 SubgroupMatrixMultiplyAccumulateINTEL
  {IR(36947, 26), 375}, // 816 SubgroupReadInvocationKHR
  {IR(43180, 25), 602}, // 817 SubgroupShuffleDownINTEL
  {IR(14277, 21), 601}, // 818 SubgroupShuffleINTEL
  {IR(43205, 23), 603}, // 819 SubgroupShuffleUpINTEL
  {IR(43228, 24), 604}, // 820 SubgroupShuffleXorINTEL
  {IR(34121, 7), 229}, // 821 Switch
  {IR(52167, 24), 847}, // 822 TaskSequenceAsyncALTERA
  {IR(52191, 23), 847}, // 823 TaskSequenceAsyncINTEL
  {IR(52118, 25), 846}, // 824 TaskSequenceCreateALTERA
  {IR(52143, 24), 846}, // 825 TaskSequenceCreateINTEL
  {IR(52214, 22), 848}, // 826 TaskSequenceGetALTERA
  {IR(52236, 21), 848}, // 827 TaskSequenceGetINTEL
  {IR(52257, 26), 849}, // 828 TaskSequenceReleaseALTERA
  {IR(52283, 25), 849}, // 829 TaskSequenceReleaseINTEL
  {IR(42523, 27), 578}, // 830 TensorLayoutSetBlockSizeNV
  {IR(42387, 28), 571}, // 831 TensorLayoutSetClampValueNV
  {IR(42316, 27), 568}, // 832 TensorLayoutSetDimensionNV
  {IR(42343, 24), 569}, // 833 TensorLayoutSetStrideNV
  {IR(42367, 20), 570}, // 834 TensorLayoutSliceNV
  {IR(36539, 19), 350}, // 835 TensorQuerySizeARM
  {IR(36510, 14), 348}, // 836 TensorReadARM
  {IR(42503, 20), 577}, // 837 TensorViewSetClipNV
  {IR(42434, 25), 573}, // 838 TensorViewSetDimensionNV
  {IR(42459, 22), 574}, // 839 TensorViewSetStrideNV
  {IR(36524, 15), 349}, // 840 TensorWriteARM
  {IR(36651, 20), 359}, // 841 TerminateInvocation
  {IR(37112, 16), 382}, // 842 TerminateRayKHR
  {IR(41357, 15), 538}, // 843 TerminateRayNV
  {IR(41380, 14), 540}, // 844 TraceMotionNV
  {IR(41372, 8), 539}, // 845 TraceNV
  {IR(37024, 12), 378}, // 846 TraceRayKHR
  {IR(41394, 17), 541}, // 847 TraceRayMotionNV
  {IR(31973, 10), 76}, // 848 Transpose
  {IR(41461, 29), 543}, // 849 TypeAccelerationStructureKHR
  {IR(41490, 28), 543}, // 850 TypeAccelerationStructureNV
  {IR(30922, 10), 25}, // 851 TypeArray
  {IR(44165, 37), 647}, // 852 TypeAvcImeDualReferenceStreaminINTEL
  {IR(43900, 23), 638}, // 853 TypeAvcImePayloadINTEL
  {IR(44082, 44), 645}, // 854 TypeAvcImeResultDualReferenceStreamoutINTEL
  {IR(44014, 22), 643}, // 855 TypeAvcImeResultINTEL
  {IR(44036, 46), 644}, // 856 TypeAvcImeResultSingleReferenceStreamoutINTEL
  {IR(44126, 39), 646}, // 857 TypeAvcImeSingleReferenceStreaminINTEL
  {IR(43969, 23), 641}, // 858 TypeAvcMcePayloadINTEL
  {IR(43992, 22), 642}, // 859 TypeAvcMceResultINTEL
  {IR(43923, 23), 639}, // 860 TypeAvcRefPayloadINTEL
  {IR(44202, 22), 648}, // 861 TypeAvcRefResultINTEL
  {IR(43946, 23), 640}, // 862 TypeAvcSicPayloadINTEL
  {IR(44224, 22), 649}, // 863 TypeAvcSicResultINTEL
  {IR(30684, 9), 17}, // 864 TypeBool
  {IR(38542, 14), 439}, // 865 TypeBufferEXT
  {IR(51833, 23), 836}, // 866 TypeBufferSurfaceINTEL
  {IR(37293, 25), 389}, // 867 TypeCooperativeMatrixKHR
  {IR(41783, 24), 553}, // 868 TypeCooperativeMatrixNV
  {IR(39946, 24), 492}, // 869 TypeCooperativeVectorNV
  {IR(31037, 16), 32}, // 870 TypeDeviceEvent
  {IR(31027, 10), 31}, // 871 TypeEvent
  {IR(30738, 10), 19}, // 872 TypeFloat
  {IR(31086, 19), 36}, // 873 TypeForwardPointer
  {IR(31014, 13), 30}, // 874 TypeFunction
  {IR(36638, 13), 357}, // 875 TypeGraphARM
  {IR(40718, 17), 515}, // 876 TypeHitObjectEXT
  {IR(39891, 16), 490}, // 877 TypeHitObjectNV
  {IR(30883, 10), 22}, // 878 TypeImage
  {IR(30693, 8), 18}, // 879 TypeInt
  {IR(30759, 11), 21}, // 880 TypeMatrix
  {IR(35468, 17), 300}, // 881 TypeNamedBarrier
  {IR(38344, 25), 431}, // 882 TypeNodePayloadArrayAMDX
  {IR(30960, 11), 28}, // 883 TypeOpaque
  {IR(31077, 9), 35}, // 884 TypePipe
  {IR(35346, 16), 295}, // 885 TypePipeStorage
  {IR(31002, 12), 29}, // 886 TypePointer
  {IR(31067, 10), 34}, // 887 TypeQueue
  {IR(37572, 16), 397}, // 888 TypeRayQueryKHR
  {IR(31053, 14), 33}, // 889 TypeReserveId
  {IR(30932, 17), 26}, // 890 TypeRuntimeArray
  {IR(30905, 17), 24}, // 891 TypeSampledImage
  {IR(30893, 12), 23}, // 892 TypeSampler
  {IR(30949, 11), 27}, // 893 TypeStruct
  {IR(51856, 25), 837}, // 894 TypeStructContinuedINTEL
  {IR(52308, 23), 850}, // 895 TypeTaskSequenceALTERA
  {IR(52331, 22), 850}, // 896 TypeTaskSequenceINTEL
  {IR(36454, 14), 347}, // 897 TypeTensorARM
  {IR(42259, 19), 565}, // 898 TypeTensorLayoutNV
  {IR(42278, 17), 566}, // 899 TypeTensorViewNV
  {IR(36671, 22), 360}, // 900 TypeUntypedPointerKHR
  {IR(30748, 11), 20}, // 901 TypeVector
  {IR(39930, 16), 492}, // 902 TypeVectorIdEXT
  {IR(43882, 18), 637}, // 903 TypeVmeImageINTEL
  {IR(30675, 9), 16}, // 904 TypeVoid
  {IR(43511, 13), 616}, // 905 UAddSatINTEL
  {IR(43538, 14), 618}, // 906 UAverageINTEL
  {IR(43573, 21), 620}, // 907 UAverageRoundedINTEL
  {IR(32490, 9), 103}, // 908 UConvert
  {IR(43423, 24), 611}, // 909 UCountLeadingZerosINTEL
  {IR(43447, 25), 612}, // 910 UCountTrailingZerosINTEL
  {IR(32702, 5), 123}, // 911 UDiv
  {IR(37188, 5), 384}, // 912 UDot
  {IR(37241, 11), 387}, // 913 UDotAccSat
  {IR(37252, 14), 387}, // 914 UDotAccSatKHR
  {IR(37193, 8), 384}, // 915 UDotKHR
  {IR(33062, 13), 160}, // 916 UGreaterThan
  {IR(33088, 18), 162}, // 917 UGreaterThanEqual
  {IR(33124, 10), 164}, // 918 ULessThan
  {IR(33144, 15), 166}, // 919 ULessThanEqual
  {IR(32717, 5), 126}, // 920 UMod
  {IR(43635, 15), 624}, // 921 UMul32x16INTEL
  {IR(32870, 13), 140}, // 922 UMulExtended
  {IR(43607, 13), 622}, // 923 USubSatINTEL
  {IR(30187, 6), 1}, // 924 Undef
  {IR(32967, 10), 151}, // 925 Unordered
  {IR(34152, 12), 233}, // 926 Unreachable
  {IR(36712, 22), 362}, // 927 UntypedAccessChainKHR
  {IR(36849, 22), 368}, // 928 UntypedArrayLengthKHR
  {IR(36999, 25), 377}, // 929 UntypedGroupAsyncCopyKHR
  {IR(38573, 28), 442}, // 930 UntypedImageTexelPointerEXT
  {IR(36734, 30), 363}, // 931 UntypedInBoundsAccessChainKHR
  {IR(36816, 33), 367}, // 932 UntypedInBoundsPtrAccessChainKHR
  {IR(36871, 19), 369}, // 933 UntypedPrefetchKHR
  {IR(36791, 25), 366}, // 934 UntypedPtrAccessChainKHR
  {IR(36693, 19), 361}, // 935 UntypedVariableKHR
  {IR(16847, 32), 862}, // 936 UntypedVariableLengthArrayINTEL
  {IR(31498, 9), 52}, // 937 Variable
  {IR(14733, 25), 754}, // 938 VariableLengthArrayINTEL
  {IR(31855, 21), 69}, // 939 VectorExtractDynamic
  {IR(31876, 20), 70}, // 940 VectorInsertDynamic
  {IR(31896, 14), 71}, // 941 VectorShuffle
  {IR(32778, 18), 133}, // 942 VectorTimesMatrix
  {IR(32742, 18), 131}, // 943 VectorTimesScalar
  {IR(43868, 14), 636}, // 944 VmeImageINTEL
  {IR(40260, 33), 501}, // 945 WritePackedPrimitiveIndices4x8NV
  {IR(34377, 10), 250}, // 946 WritePipe
  {IR(51121, 24), 816}, // 947 WritePipeBlockingALTERA
  {IR(51145, 23), 816}, // 948 WritePipeBlockingINTEL
}};

// Extended instruction descriptions, ordered by (extinst enum, opcode value).
// The fields in order are:
//   enum value
//   operands, an IndexRange into kOperandSpans
//   name, a character-counting IndexRange into kStrings
//   capabilities, an IndexRange into kCapabilitySpans
static const std::array<ExtInstDesc, 501> kExtInstByValue{{
    {0,IR(811, 2),IR(53294, 5),IR(1, 0)}, // CALL in arm_experimental_ml_operations
    {0,IR(765, 9),IR(53299, 8),IR(1, 0)}, // MIN_SAD in arm_motion_engine_100
    {1,IR(765, 9),IR(53307, 13),IR(1, 0)}, // MIN_SAD_COST in arm_motion_engine_100
    {2,IR(471, 8),IR(53320, 8),IR(1, 0)}, // RAW_SAD in arm_motion_engine_100
    {0,IR(0, 0),IR(53328, 14),IR(1, 0)}, // DebugInfoNone in debuginfo
    {1,IR(52, 3),IR(53342, 21),IR(1, 0)}, // DebugCompilationUnit in debuginfo
    {2,IR(813, 3),IR(53415, 15),IR(1, 0)}, // DebugTypeBasic in debuginfo
    {3,IR(816, 3),IR(53464, 17),IR(1, 0)}, // DebugTypePointer in debuginfo
    {4,IR(819, 2),IR(53519, 19),IR(1, 0)}, // DebugTypeQualifier in debuginfo
    {5,IR(168, 2),IR(53538, 15),IR(1, 0)}, // DebugTypeArray in debuginfo
    {6,IR(261, 2),IR(53553, 16),IR(1, 0)}, // DebugTypeVector in debuginfo
    {7,IR(821, 6),IR(53569, 13),IR(1, 0)}, // DebugTypedef in debuginfo
    {8,IR(168, 2),IR(53582, 18),IR(1, 0)}, // DebugTypeFunction in debuginfo
    {9,IR(827, 9),IR(53600, 14),IR(1, 0)}, // DebugTypeEnum in debuginfo
    {10,IR(836, 9),IR(53652, 19),IR(1, 0)}, // DebugTypeComposite in debuginfo
    {11,IR(845, 10),IR(53671, 16),IR(1, 0)}, // DebugTypeMember in debuginfo
    {12,IR(855, 5),IR(53687, 21),IR(1, 0)}, // DebugTypeInheritance in debuginfo
    {13,IR(36, 2),IR(53708, 21),IR(1, 0)}, // DebugTypePtrToMember in debuginfo
    {14,IR(168, 2),IR(53729, 18),IR(1, 0)}, // DebugTypeTemplate in debuginfo
    {15,IR(860, 6),IR(53747, 27),IR(1, 0)}, // DebugTypeTemplateParameter in debuginfo
    {16,IR(866, 5),IR(53774, 35),IR(1, 0)}, // DebugTypeTemplateTemplateParameter in debuginfo
    {17,IR(871, 5),IR(53809, 31),IR(1, 0)}, // DebugTypeTemplateParameterPack in debuginfo
    {18,IR(845, 10),IR(53840, 20),IR(1, 0)}, // DebugGlobalVariable in debuginfo
    {19,IR(876, 8),IR(53860, 25),IR(1, 0)}, // DebugFunctionDeclaration in debuginfo
    {20,IR(884, 11),IR(53885, 14),IR(1, 0)}, // DebugFunction in debuginfo
    {21,IR(895, 5),IR(53899, 18),IR(1, 0)}, // DebugLexicalBlock in debuginfo
    {22,IR(900, 3),IR(53917, 31),IR(1, 0)}, // DebugLexicalBlockDiscriminator in debuginfo
    {23,IR(903, 2),IR(53948, 11),IR(1, 0)}, // DebugScope in debuginfo
    {24,IR(0, 0),IR(53959, 13),IR(1, 0)}, // DebugNoScope in debuginfo
    {25,IR(905, 3),IR(53972, 15),IR(1, 0)}, // DebugInlinedAt in debuginfo
    {26,IR(908, 7),IR(54029, 19),IR(1, 0)}, // DebugLocalVariable in debuginfo
    {27,IR(36, 2),IR(54048, 21),IR(1, 0)}, // DebugInlinedVariable in debuginfo
    {28,IR(33, 3),IR(54069, 13),IR(1, 0)}, // DebugDeclare in debuginfo
    {29,IR(375, 3),IR(54082, 11),IR(1, 0)}, // DebugValue in debuginfo
    {30,IR(915, 2),IR(54126, 15),IR(1, 0)}, // DebugOperation in debuginfo
    {31,IR(742, 1),IR(54141, 16),IR(1, 0)}, // DebugExpression in debuginfo
    {32,IR(917, 4),IR(54157, 14),IR(1, 0)}, // DebugMacroDef in debuginfo
    {33,IR(900, 3),IR(54171, 16),IR(1, 0)}, // DebugMacroUndef in debuginfo
    {1,IR(10, 1),IR(54187, 6),IR(1, 0)}, // Round in glsl_std_450
    {2,IR(10, 1),IR(54193, 10),IR(1, 0)}, // RoundEven in glsl_std_450
    {3,IR(10, 1),IR(54203, 6),IR(1, 0)}, // Trunc in glsl_std_450
    {4,IR(10, 1),IR(54209, 5),IR(1, 0)}, // FAbs in glsl_std_450
    {5,IR(10, 1),IR(54214, 5),IR(1, 0)}, // SAbs in glsl_std_450
    {6,IR(10, 1),IR(54219, 6),IR(1, 0)}, // FSign in glsl_std_450
    {7,IR(10, 1),IR(54225, 6),IR(1, 0)}, // SSign in glsl_std_450
    {8,IR(10, 1),IR(54231, 6),IR(1, 0)}, // Floor in glsl_std_450
    {9,IR(10, 1),IR(54237, 5),IR(1, 0)}, // Ceil in glsl_std_450
    {10,IR(10, 1),IR(54242, 6),IR(1, 0)}, // Fract in glsl_std_450
    {11,IR(10, 1),IR(54248, 8),IR(1, 0)}, // Radians in glsl_std_450
    {12,IR(10, 1),IR(54256, 8),IR(1, 0)}, // Degrees in glsl_std_450
    {13,IR(10, 1),IR(54264, 4),IR(1, 0)}, // Sin in glsl_std_450
    {14,IR(10, 1),IR(54268, 4),IR(1, 0)}, // Cos in glsl_std_450
    {15,IR(10, 1),IR(54272, 4),IR(1, 0)}, // Tan in glsl_std_450
    {16,IR(10, 1),IR(54276, 5),IR(1, 0)}, // Asin in glsl_std_450
    {17,IR(10, 1),IR(54281, 5),IR(1, 0)}, // Acos in glsl_std_450
    {18,IR(10, 1),IR(54286, 5),IR(1, 0)}, // Atan in glsl_std_450
    {19,IR(10, 1),IR(54291, 5),IR(1, 0)}, // Sinh in glsl_std_450
    {20,IR(10, 1),IR(54296, 5),IR(1, 0)}, // Cosh in glsl_std_450
    {21,IR(10, 1),IR(54301, 5),IR(1, 0)}, // Tanh in glsl_std_450
    {22,IR(10, 1),IR(54306, 6),IR(1, 0)}, // Asinh in glsl_std_450
    {23,IR(10, 1),IR(54312, 6),IR(1, 0)}, // Acosh in glsl_std_450
    {24,IR(10, 1),IR(54318, 6),IR(1, 0)}, // Atanh in glsl_std_450
    {25,IR(36, 2),IR(54324, 6),IR(1, 0)}, // Atan2 in glsl_std_450
    {26,IR(36, 2),IR(54330, 4),IR(1, 0)}, // Pow in glsl_std_450
    {27,IR(10, 1),IR(54334, 4),IR(1, 0)}, // Exp in glsl_std_450
    {28,IR(10, 1),IR(54338, 4),IR(1, 0)}, // Log in glsl_std_450
    {29,IR(10, 1),IR(54342, 5),IR(1, 0)}, // Exp2 in glsl_std_450
    {30,IR(10, 1),IR(54347, 5),IR(1, 0)}, // Log2 in glsl_std_450
    {31,IR(10, 1),IR(54352, 5),IR(1, 0)}, // Sqrt in glsl_std_450
    {32,IR(10, 1),IR(54357, 12),IR(1, 0)}, // InverseSqrt in glsl_std_450
    {33,IR(10, 1),IR(54369, 12),IR(1, 0)}, // Determinant in glsl_std_450
    {34,IR(10, 1),IR(54381, 14),IR(1, 0)}, // MatrixInverse in glsl_std_450
    {35,IR(36, 2),IR(54395, 5),IR(1, 0)}, // Modf in glsl_std_450
    {36,IR(10, 1),IR(54400, 11),IR(1, 0)}, // ModfStruct in glsl_std_450
    {37,IR(36, 2),IR(54411, 5),IR(1, 0)}, // FMin in glsl_std_450
    {38,IR(36, 2),IR(54416, 5),IR(1, 0)}, // UMin in glsl_std_450
    {39,IR(36, 2),IR(54421, 5),IR(1, 0)}, // SMin in glsl_std_450
    {40,IR(36, 2),IR(54426, 5),IR(1, 0)}, // FMax in glsl_std_450
    {41,IR(36, 2),IR(54431, 5),IR(1, 0)}, // UMax in glsl_std_450
    {42,IR(36, 2),IR(54436, 5),IR(1, 0)}, // SMax in glsl_std_450
    {43,IR(33, 3),IR(54441, 7),IR(1, 0)}, // FClamp in glsl_std_450
    {44,IR(33, 3),IR(54448, 7),IR(1, 0)}, // UClamp in glsl_std_450
    {45,IR(33, 3),IR(54455, 7),IR(1, 0)}, // SClamp in glsl_std_450
    {46,IR(33, 3),IR(54462, 5),IR(1, 0)}, // FMix in glsl_std_450
    {47,IR(33, 3),IR(54467, 5),IR(1, 0)}, // IMix in glsl_std_450
    {48,IR(36, 2),IR(54472, 5),IR(1, 0)}, // Step in glsl_std_450
    {49,IR(33, 3),IR(54477, 11),IR(1, 0)}, // SmoothStep in glsl_std_450
    {50,IR(33, 3),IR(54488, 4),IR(1, 0)}, // Fma in glsl_std_450
    {51,IR(36, 2),IR(54492, 6),IR(1, 0)}, // Frexp in glsl_std_450
    {52,IR(10, 1),IR(54498, 12),IR(1, 0)}, // FrexpStruct in glsl_std_450
    {53,IR(36, 2),IR(54510, 6),IR(1, 0)}, // Ldexp in glsl_std_450
    {54,IR(10, 1),IR(54516, 13),IR(1, 0)}, // PackSnorm4x8 in glsl_std_450
    {55,IR(10, 1),IR(54529, 13),IR(1, 0)}, // PackUnorm4x8 in glsl_std_450
    {56,IR(10, 1),IR(54542, 14),IR(1, 0)}, // PackSnorm2x16 in glsl_std_450
    {57,IR(10, 1),IR(54556, 14),IR(1, 0)}, // PackUnorm2x16 in glsl_std_450
    {58,IR(10, 1),IR(54570, 13),IR(1, 0)}, // PackHalf2x16 in glsl_std_450
    {59,IR(10, 1),IR(54583, 15),IR(351, 1)}, // PackDouble2x32 in glsl_std_450
    {60,IR(10, 1),IR(54598, 16),IR(1, 0)}, // UnpackSnorm2x16 in glsl_std_450
    {61,IR(10, 1),IR(54614, 16),IR(1, 0)}, // UnpackUnorm2x16 in glsl_std_450
    {62,IR(10, 1),IR(54630, 15),IR(1, 0)}, // UnpackHalf2x16 in glsl_std_450
    {63,IR(10, 1),IR(54645, 15),IR(1, 0)}, // UnpackSnorm4x8 in glsl_std_450
    {64,IR(10, 1),IR(54660, 15),IR(1, 0)}, // UnpackUnorm4x8 in glsl_std_450
    {65,IR(10, 1),IR(54675, 17),IR(351, 1)}, // UnpackDouble2x32 in glsl_std_450
    {66,IR(10, 1),IR(54692, 7),IR(1, 0)}, // Length in glsl_std_450
    {67,IR(36, 2),IR(54699, 9),IR(1, 0)}, // Distance in glsl_std_450
    {68,IR(36, 2),IR(54708, 6),IR(1, 0)}, // Cross in glsl_std_450
    {69,IR(10, 1),IR(54714, 10),IR(1, 0)}, // Normalize in glsl_std_450
    {70,IR(33, 3),IR(54724, 12),IR(1, 0)}, // FaceForward in glsl_std_450
    {71,IR(36, 2),IR(54736, 8),IR(1, 0)}, // Reflect in glsl_std_450
    {72,IR(33, 3),IR(54744, 8),IR(1, 0)}, // Refract in glsl_std_450
    {73,IR(10, 1),IR(54752, 9),IR(1, 0)}, // FindILsb in glsl_std_450
    {74,IR(10, 1),IR(54761, 9),IR(1, 0)}, // FindSMsb in glsl_std_450
    {75,IR(10, 1),IR(54770, 9),IR(1, 0)}, // FindUMsb in glsl_std_450
    {76,IR(10, 1),IR(54779, 22),IR(352, 1)}, // InterpolateAtCentroid in glsl_std_450
    {77,IR(36, 2),IR(54801, 20),IR(352, 1)}, // InterpolateAtSample in glsl_std_450
    {78,IR(36, 2),IR(54821, 20),IR(352, 1)}, // InterpolateAtOffset in glsl_std_450
    {79,IR(36, 2),IR(54841, 5),IR(1, 0)}, // NMin in glsl_std_450
    {80,IR(36, 2),IR(54846, 5),IR(1, 0)}, // NMax in glsl_std_450
    {81,IR(33, 3),IR(54851, 7),IR(1, 0)}, // NClamp in glsl_std_450
    {1,IR(399, 5),IR(6112, 7),IR(1, 0)}, // Kernel in nonsemantic_clspvreflection
    {2,IR(921, 5),IR(54858, 13),IR(1, 0)}, // ArgumentInfo in nonsemantic_clspvreflection
    {3,IR(593, 5),IR(54871, 22),IR(1, 0)}, // ArgumentStorageBuffer in nonsemantic_clspvreflection
    {4,IR(593, 5),IR(54893, 16),IR(1, 0)}, // ArgumentUniform in nonsemantic_clspvreflection
    {5,IR(557, 7),IR(54909, 25),IR(1, 0)}, // ArgumentPodStorageBuffer in nonsemantic_clspvreflection
    {6,IR(557, 7),IR(54934, 19),IR(1, 0)}, // ArgumentPodUniform in nonsemantic_clspvreflection
    {7,IR(593, 5),IR(54953, 24),IR(1, 0)}, // ArgumentPodPushConstant in nonsemantic_clspvreflection
    {8,IR(593, 5),IR(54977, 21),IR(1, 0)}, // ArgumentSampledImage in nonsemantic_clspvreflection
    {9,IR(593, 5),IR(54998, 21),IR(1, 0)}, // ArgumentStorageImage in nonsemantic_clspvreflection
    {10,IR(593, 5),IR(55019, 16),IR(1, 0)}, // ArgumentSampler in nonsemantic_clspvreflection
    {11,IR(593, 5),IR(55035, 18),IR(1, 0)}, // ArgumentWorkgroup in nonsemantic_clspvreflection
    {12,IR(33, 3),IR(55053, 26),IR(1, 0)}, // SpecConstantWorkgroupSize in nonsemantic_clspvreflection
    {13,IR(33, 3),IR(55079, 25),IR(1, 0)}, // SpecConstantGlobalOffset in nonsemantic_clspvreflection
    {14,IR(10, 1),IR(55104, 20),IR(1, 0)}, // SpecConstantWorkDim in nonsemantic_clspvreflection
    {15,IR(36, 2),IR(55124, 25),IR(1, 0)}, // PushConstantGlobalOffset in nonsemantic_clspvreflection
    {16,IR(36, 2),IR(55149, 30),IR(1, 0)}, // PushConstantEnqueuedLocalSize in nonsemantic_clspvreflection
    {17,IR(36, 2),IR(55179, 23),IR(1, 0)}, // PushConstantGlobalSize in nonsemantic_clspvreflection
    {18,IR(36, 2),IR(55202, 25),IR(1, 0)}, // PushConstantRegionOffset in nonsemantic_clspvreflection
    {19,IR(36, 2),IR(55227, 26),IR(1, 0)}, // PushConstantNumWorkgroups in nonsemantic_clspvreflection
    {20,IR(36, 2),IR(55253, 30),IR(1, 0)}, // PushConstantRegionGroupOffset in nonsemantic_clspvreflection
    {21,IR(33, 3),IR(55283, 26),IR(1, 0)}, // ConstantDataStorageBuffer in nonsemantic_clspvreflection
    {22,IR(33, 3),IR(55309, 20),IR(1, 0)}, // ConstantDataUniform in nonsemantic_clspvreflection
    {23,IR(33, 3),IR(9729, 15),IR(1, 0)}, // LiteralSampler in nonsemantic_clspvreflection
    {24,IR(296, 4),IR(55329, 30),IR(1, 0)}, // PropertyRequiredWorkgroupSize in nonsemantic_clspvreflection
    {25,IR(10, 1),IR(55359, 28),IR(1, 0)}, // SpecConstantSubgroupMaxSize in nonsemantic_clspvreflection
    {26,IR(593, 5),IR(55387, 28),IR(1, 0)}, // ArgumentPointerPushConstant in nonsemantic_clspvreflection
    {27,IR(557, 7),IR(55415, 23),IR(1, 0)}, // ArgumentPointerUniform in nonsemantic_clspvreflection
    {28,IR(33, 3),IR(55438, 35),IR(1, 0)}, // ProgramScopeVariablesStorageBuffer in nonsemantic_clspvreflection
    {29,IR(33, 3),IR(55473, 38),IR(1, 0)}, // ProgramScopeVariablePointerRelocation in nonsemantic_clspvreflection
    {30,IR(296, 4),IR(55511, 42),IR(1, 0)}, // ImageArgumentInfoChannelOrderPushConstant in nonsemantic_clspvreflection
    {31,IR(296, 4),IR(55553, 45),IR(1, 0)}, // ImageArgumentInfoChannelDataTypePushConstant in nonsemantic_clspvreflection
    {32,IR(535, 6),IR(55598, 37),IR(1, 0)}, // ImageArgumentInfoChannelOrderUniform in nonsemantic_clspvreflection
    {33,IR(535, 6),IR(55635, 40),IR(1, 0)}, // ImageArgumentInfoChannelDataTypeUniform in nonsemantic_clspvreflection
    {34,IR(593, 5),IR(55675, 27),IR(1, 0)}, // ArgumentStorageTexelBuffer in nonsemantic_clspvreflection
    {35,IR(593, 5),IR(55702, 27),IR(1, 0)}, // ArgumentUniformTexelBuffer in nonsemantic_clspvreflection
    {36,IR(33, 3),IR(55729, 32),IR(1, 0)}, // ConstantDataPointerPushConstant in nonsemantic_clspvreflection
    {37,IR(33, 3),IR(55761, 40),IR(1, 0)}, // ProgramScopeVariablePointerPushConstant in nonsemantic_clspvreflection
    {38,IR(375, 3),IR(55801, 11),IR(1, 0)}, // PrintfInfo in nonsemantic_clspvreflection
    {39,IR(33, 3),IR(55812, 26),IR(1, 0)}, // PrintfBufferStorageBuffer in nonsemantic_clspvreflection
    {40,IR(33, 3),IR(55838, 32),IR(1, 0)}, // PrintfBufferPointerPushConstant in nonsemantic_clspvreflection
    {41,IR(296, 4),IR(55870, 34),IR(1, 0)}, // NormalizedSamplerMaskPushConstant in nonsemantic_clspvreflection
    {42,IR(36, 2),IR(55904, 22),IR(1, 0)}, // WorkgroupVariableSize in nonsemantic_clspvreflection
    {1,IR(168, 2),IR(55926, 12),IR(1, 0)}, // DebugPrintf in nonsemantic_debugprintf
    {1,IR(36, 2),IR(55938, 11),IR(1, 0)}, // DebugGraph in nonsemantic_graph_debuginfo
    {2,IR(375, 3),IR(54126, 15),IR(1, 0)}, // DebugOperation in nonsemantic_graph_debuginfo
    {3,IR(926, 3),IR(55949, 12),IR(1, 0)}, // DebugTensor in nonsemantic_graph_debuginfo
    {0,IR(0, 0),IR(53328, 14),IR(1, 0)}, // DebugInfoNone in nonsemantic_shader_debuginfo
    {1,IR(296, 4),IR(53342, 21),IR(1, 0)}, // DebugCompilationUnit in nonsemantic_shader_debuginfo
    {2,IR(593, 5),IR(53415, 15),IR(1, 0)}, // DebugTypeBasic in nonsemantic_shader_debuginfo
    {3,IR(33, 3),IR(53464, 17),IR(1, 0)}, // DebugTypePointer in nonsemantic_shader_debuginfo
    {4,IR(36, 2),IR(53519, 19),IR(1, 0)}, // DebugTypeQualifier in nonsemantic_shader_debuginfo
    {5,IR(168, 2),IR(53538, 15),IR(1, 0)}, // DebugTypeArray in nonsemantic_shader_debuginfo
    {6,IR(36, 2),IR(53553, 16),IR(1, 0)}, // DebugTypeVector in nonsemantic_shader_debuginfo
    {7,IR(535, 6),IR(53569, 13),IR(1, 0)}, // DebugTypedef in nonsemantic_shader_debuginfo
    {8,IR(375, 3),IR(53582, 18),IR(1, 0)}, // DebugTypeFunction in nonsemantic_shader_debuginfo
    {9,IR(929, 9),IR(53600, 14),IR(1, 0)}, // DebugTypeEnum in nonsemantic_shader_debuginfo
    {10,IR(938, 10),IR(53652, 19),IR(1, 0)}, // DebugTypeComposite in nonsemantic_shader_debuginfo
    {11,IR(948, 9),IR(53671, 16),IR(1, 0)}, // DebugTypeMember in nonsemantic_shader_debuginfo
    {12,IR(296, 4),IR(53687, 21),IR(1, 0)}, // DebugTypeInheritance in nonsemantic_shader_debuginfo
    {13,IR(36, 2),IR(53708, 21),IR(1, 0)}, // DebugTypePtrToMember in nonsemantic_shader_debuginfo
    {14,IR(168, 2),IR(53729, 18),IR(1, 0)}, // DebugTypeTemplate in nonsemantic_shader_debuginfo
    {15,IR(535, 6),IR(53747, 27),IR(1, 0)}, // DebugTypeTemplateParameter in nonsemantic_shader_debuginfo
    {16,IR(675, 5),IR(53774, 35),IR(1, 0)}, // DebugTypeTemplateTemplateParameter in nonsemantic_shader_debuginfo
    {17,IR(957, 5),IR(53809, 31),IR(1, 0)}, // DebugTypeTemplateParameterPack in nonsemantic_shader_debuginfo
    {18,IR(962, 10),IR(53840, 20),IR(1, 0)}, // DebugGlobalVariable in nonsemantic_shader_debuginfo
    {19,IR(471, 8),IR(53860, 25),IR(1, 0)}, // DebugFunctionDeclaration in nonsemantic_shader_debuginfo
    {20,IR(962, 10),IR(53885, 14),IR(1, 0)}, // DebugFunction in nonsemantic_shader_debuginfo
    {21,IR(593, 5),IR(53899, 18),IR(1, 0)}, // DebugLexicalBlock in nonsemantic_shader_debuginfo
    {22,IR(33, 3),IR(53917, 31),IR(1, 0)}, // DebugLexicalBlockDiscriminator in nonsemantic_shader_debuginfo
    {23,IR(903, 2),IR(53948, 11),IR(1, 0)}, // DebugScope in nonsemantic_shader_debuginfo
    {24,IR(0, 0),IR(53959, 13),IR(1, 0)}, // DebugNoScope in nonsemantic_shader_debuginfo
    {25,IR(926, 3),IR(53972, 15),IR(1, 0)}, // DebugInlinedAt in nonsemantic_shader_debuginfo
    {26,IR(972, 8),IR(54029, 19),IR(1, 0)}, // DebugLocalVariable in nonsemantic_shader_debuginfo
    {27,IR(36, 2),IR(54048, 21),IR(1, 0)}, // DebugInlinedVariable in nonsemantic_shader_debuginfo
    {28,IR(980, 4),IR(54069, 13),IR(1, 0)}, // DebugDeclare in nonsemantic_shader_debuginfo
    {29,IR(980, 4),IR(54082, 11),IR(1, 0)}, // DebugValue in nonsemantic_shader_debuginfo
    {30,IR(168, 2),IR(54126, 15),IR(1, 0)}, // DebugOperation in nonsemantic_shader_debuginfo
    {31,IR(742, 1),IR(54141, 16),IR(1, 0)}, // DebugExpression in nonsemantic_shader_debuginfo
    {32,IR(580, 4),IR(54157, 14),IR(1, 0)}, // DebugMacroDef in nonsemantic_shader_debuginfo
    {33,IR(33, 3),IR(54171, 16),IR(1, 0)}, // DebugMacroUndef in nonsemantic_shader_debuginfo
    {34,IR(516, 7),IR(55961, 20),IR(1, 0)}, // DebugImportedEntity in nonsemantic_shader_debuginfo
    {35,IR(903, 2),IR(55981, 12),IR(1, 0)}, // DebugSource in nonsemantic_shader_debuginfo
    {101,IR(36, 2),IR(55993, 24),IR(1, 0)}, // DebugFunctionDefinition in nonsemantic_shader_debuginfo
    {102,IR(10, 1),IR(56017, 21),IR(1, 0)}, // DebugSourceContinued in nonsemantic_shader_debuginfo
    {103,IR(675, 5),IR(56038, 10),IR(1, 0)}, // DebugLine in nonsemantic_shader_debuginfo
    {104,IR(0, 0),IR(56048, 12),IR(1, 0)}, // DebugNoLine in nonsemantic_shader_debuginfo
    {105,IR(36, 2),IR(56060, 21),IR(1, 0)}, // DebugBuildIdentifier in nonsemantic_shader_debuginfo
    {106,IR(10, 1),IR(56081, 17),IR(1, 0)}, // DebugStoragePath in nonsemantic_shader_debuginfo
    {107,IR(593, 5),IR(56098, 16),IR(1, 0)}, // DebugEntryPoint in nonsemantic_shader_debuginfo
    {108,IR(33, 3),IR(56114, 16),IR(1, 0)}, // DebugTypeMatrix in nonsemantic_shader_debuginfo
    {109,IR(36, 2),IR(56130, 21),IR(1, 0)}, // DebugTypeVectorIdEXT in nonsemantic_shader_debuginfo
    {110,IR(675, 5),IR(56151, 30),IR(1, 0)}, // DebugTypeCooperativeMatrixKHR in nonsemantic_shader_debuginfo
    {1,IR(765, 9),IR(56181, 14),IR(1, 0)}, // Configuration in nonsemantic_vkspreflection
    {2,IR(10, 1),IR(56195, 13),IR(1, 0)}, // StartCounter in nonsemantic_vkspreflection
    {3,IR(10, 1),IR(56208, 12),IR(1, 0)}, // StopCounter in nonsemantic_vkspreflection
    {4,IR(296, 4),IR(56220, 14),IR(1, 0)}, // PushConstants in nonsemantic_vkspreflection
    {5,IR(33, 3),IR(56234, 23),IR(1, 0)}, // SpecializationMapEntry in nonsemantic_vkspreflection
    {6,IR(984, 15),IR(56257, 20),IR(1, 0)}, // DescriptorSetBuffer in nonsemantic_vkspreflection
    {7,IR(999, 33),IR(56277, 19),IR(1, 0)}, // DescriptorSetImage in nonsemantic_vkspreflection
    {8,IR(1032, 19),IR(56296, 21),IR(1, 0)}, // DescriptorSetSampler in nonsemantic_vkspreflection
    {0,IR(0, 0),IR(53328, 14),IR(1, 0)}, // DebugInfoNone in opencl_debuginfo_100
    {1,IR(1051, 4),IR(53342, 21),IR(1, 0)}, // DebugCompilationUnit in opencl_debuginfo_100
    {2,IR(1055, 3),IR(53415, 15),IR(1, 0)}, // DebugTypeBasic in opencl_debuginfo_100
    {3,IR(1058, 3),IR(53464, 17),IR(1, 0)}, // DebugTypePointer in opencl_debuginfo_100
    {4,IR(1061, 2),IR(53519, 19),IR(1, 0)}, // DebugTypeQualifier in opencl_debuginfo_100
    {5,IR(168, 2),IR(53538, 15),IR(1, 0)}, // DebugTypeArray in opencl_debuginfo_100
    {6,IR(261, 2),IR(53553, 16),IR(1, 0)}, // DebugTypeVector in opencl_debuginfo_100
    {7,IR(821, 6),IR(53569, 13),IR(1, 0)}, // DebugTypedef in opencl_debuginfo_100
    {8,IR(1063, 3),IR(53582, 18),IR(1, 0)}, // DebugTypeFunction in opencl_debuginfo_100
    {9,IR(1066, 9),IR(53600, 14),IR(1, 0)}, // DebugTypeEnum in opencl_debuginfo_100
    {10,IR(1075, 10),IR(53652, 19),IR(1, 0)}, // DebugTypeComposite in opencl_debuginfo_100
    {11,IR(1085, 10),IR(53671, 16),IR(1, 0)}, // DebugTypeMember in opencl_debuginfo_100
    {12,IR(1095, 5),IR(53687, 21),IR(1, 0)}, // DebugTypeInheritance in opencl_debuginfo_100
    {13,IR(36, 2),IR(53708, 21),IR(1, 0)}, // DebugTypePtrToMember in opencl_debuginfo_100
    {14,IR(168, 2),IR(53729, 18),IR(1, 0)}, // DebugTypeTemplate in opencl_debuginfo_100
    {15,IR(860, 6),IR(53747, 27),IR(1, 0)}, // DebugTypeTemplateParameter in opencl_debuginfo_100
    {16,IR(866, 5),IR(53774, 35),IR(1, 0)}, // DebugTypeTemplateTemplateParameter in opencl_debuginfo_100
    {17,IR(871, 5),IR(53809, 31),IR(1, 0)}, // DebugTypeTemplateParameterPack in opencl_debuginfo_100
    {18,IR(1085, 10),IR(53840, 20),IR(1, 0)}, // DebugGlobalVariable in opencl_debuginfo_100
    {19,IR(1100, 8),IR(53860, 25),IR(1, 0)}, // DebugFunctionDeclaration in opencl_debuginfo_100
    {20,IR(1108, 11),IR(53885, 14),IR(1, 0)}, // DebugFunction in opencl_debuginfo_100
    {21,IR(895, 5),IR(53899, 18),IR(1, 0)}, // DebugLexicalBlock in opencl_debuginfo_100
    {22,IR(900, 3),IR(53917, 31),IR(1, 0)}, // DebugLexicalBlockDiscriminator in opencl_debuginfo_100
    {23,IR(903, 2),IR(53948, 11),IR(1, 0)}, // DebugScope in opencl_debuginfo_100
    {24,IR(0, 0),IR(53959, 13),IR(1, 0)}, // DebugNoScope in opencl_debuginfo_100
    {25,IR(905, 3),IR(53972, 15),IR(1, 0)}, // DebugInlinedAt in opencl_debuginfo_100
    {26,IR(1119, 8),IR(54029, 19),IR(1, 0)}, // DebugLocalVariable in opencl_debuginfo_100
    {27,IR(36, 2),IR(54048, 21),IR(1, 0)}, // DebugInlinedVariable in opencl_debuginfo_100
    {28,IR(33, 3),IR(54069, 13),IR(1, 0)}, // DebugDeclare in opencl_debuginfo_100
    {29,IR(980, 4),IR(54082, 11),IR(1, 0)}, // DebugValue in opencl_debuginfo_100
    {30,IR(1127, 2),IR(54126, 15),IR(1, 0)}, // DebugOperation in opencl_debuginfo_100
    {31,IR(742, 1),IR(54141, 16),IR(1, 0)}, // DebugExpression in opencl_debuginfo_100
    {32,IR(917, 4),IR(54157, 14),IR(1, 0)}, // DebugMacroDef in opencl_debuginfo_100
    {33,IR(900, 3),IR(54171, 16),IR(1, 0)}, // DebugMacroUndef in opencl_debuginfo_100
    {34,IR(1129, 7),IR(55961, 20),IR(1, 0)}, // DebugImportedEntity in opencl_debuginfo_100
    {35,IR(903, 2),IR(55981, 12),IR(1, 0)}, // DebugSource in opencl_debuginfo_100
    {36,IR(1136, 8),IR(56617, 17),IR(1, 0)}, // DebugModuleINTEL in opencl_debuginfo_100
    {0,IR(10, 1),IR(56634, 5),IR(1, 0)}, // acos in opencl_std_100
    {1,IR(10, 1),IR(56639, 6),IR(1, 0)}, // acosh in opencl_std_100
    {2,IR(10, 1),IR(56645, 7),IR(1, 0)}, // acospi in opencl_std_100
    {3,IR(10, 1),IR(56652, 5),IR(1, 0)}, // asin in opencl_std_100
    {4,IR(10, 1),IR(56657, 6),IR(1, 0)}, // asinh in opencl_std_100
    {5,IR(10, 1),IR(56663, 7),IR(1, 0)}, // asinpi in opencl_std_100
    {6,IR(10, 1),IR(56670, 5),IR(1, 0)}, // atan in opencl_std_100
    {7,IR(36, 2),IR(56675, 6),IR(1, 0)}, // atan2 in opencl_std_100
    {8,IR(10, 1),IR(56681, 6),IR(1, 0)}, // atanh in opencl_std_100
    {9,IR(10, 1),IR(56687, 7),IR(1, 0)}, // atanpi in opencl_std_100
    {10,IR(36, 2),IR(56694, 8),IR(1, 0)}, // atan2pi in opencl_std_100
    {11,IR(10, 1),IR(56702, 5),IR(1, 0)}, // cbrt in opencl_std_100
    {12,IR(10, 1),IR(56707, 5),IR(1, 0)}, // ceil in opencl_std_100
    {13,IR(36, 2),IR(56712, 9),IR(1, 0)}, // copysign in opencl_std_100
    {14,IR(10, 1),IR(56721, 4),IR(1, 0)}, // cos in opencl_std_100
    {15,IR(10, 1),IR(56725, 5),IR(1, 0)}, // cosh in opencl_std_100
    {16,IR(10, 1),IR(56730, 6),IR(1, 0)}, // cospi in opencl_std_100
    {17,IR(10, 1),IR(56736, 5),IR(1, 0)}, // erfc in opencl_std_100
    {18,IR(10, 1),IR(56741, 4),IR(1, 0)}, // erf in opencl_std_100
    {19,IR(10, 1),IR(56745, 4),IR(1, 0)}, // exp in opencl_std_100
    {20,IR(10, 1),IR(56749, 5),IR(1, 0)}, // exp2 in opencl_std_100
    {21,IR(10, 1),IR(56754, 6),IR(1, 0)}, // exp10 in opencl_std_100
    {22,IR(10, 1),IR(56760, 6),IR(1, 0)}, // expm1 in opencl_std_100
    {23,IR(10, 1),IR(56766, 5),IR(1, 0)}, // fabs in opencl_std_100
    {24,IR(36, 2),IR(56771, 5),IR(1, 0)}, // fdim in opencl_std_100
    {25,IR(10, 1),IR(56776, 6),IR(1, 0)}, // floor in opencl_std_100
    {26,IR(33, 3),IR(56782, 4),IR(1, 0)}, // fma in opencl_std_100
    {27,IR(36, 2),IR(56786, 5),IR(1, 0)}, // fmax in opencl_std_100
    {28,IR(36, 2),IR(56791, 5),IR(1, 0)}, // fmin in opencl_std_100
    {29,IR(36, 2),IR(56796, 5),IR(1, 0)}, // fmod in opencl_std_100
    {30,IR(36, 2),IR(56801, 6),IR(1, 0)}, // fract in opencl_std_100
    {31,IR(36, 2),IR(56807, 6),IR(1, 0)}, // frexp in opencl_std_100
    {32,IR(36, 2),IR(56813, 6),IR(1, 0)}, // hypot in opencl_std_100
    {33,IR(10, 1),IR(56819, 6),IR(1, 0)}, // ilogb in opencl_std_100
    {34,IR(36, 2),IR(56825, 6),IR(1, 0)}, // ldexp in opencl_std_100
    {35,IR(10, 1),IR(56831, 7),IR(1, 0)}, // lgamma in opencl_std_100
    {36,IR(36, 2),IR(56838, 9),IR(1, 0)}, // lgamma_r in opencl_std_100
    {37,IR(10, 1),IR(56847, 4),IR(1, 0)}, // log in opencl_std_100
    {38,IR(10, 1),IR(56851, 5),IR(1, 0)}, // log2 in opencl_std_100
    {39,IR(10, 1),IR(56856, 6),IR(1, 0)}, // log10 in opencl_std_100
    {40,IR(10, 1),IR(56862, 6),IR(1, 0)}, // log1p in opencl_std_100
    {41,IR(10, 1),IR(56868, 5),IR(1, 0)}, // logb in opencl_std_100
    {42,IR(33, 3),IR(56873, 4),IR(1, 0)}, // mad in opencl_std_100
    {43,IR(36, 2),IR(56877, 7),IR(1, 0)}, // maxmag in opencl_std_100
    {44,IR(36, 2),IR(56884, 7),IR(1, 0)}, // minmag in opencl_std_100
    {45,IR(36, 2),IR(56891, 5),IR(1, 0)}, // modf in opencl_std_100
    {46,IR(10, 1),IR(56896, 4),IR(1, 0)}, // nan in opencl_std_100
    {47,IR(36, 2),IR(56900, 10),IR(1, 0)}, // nextafter in opencl_std_100
    {48,IR(36, 2),IR(56910, 4),IR(1, 0)}, // pow in opencl_std_100
    {49,IR(36, 2),IR(56914, 5),IR(1, 0)}, // pown in opencl_std_100
    {50,IR(36, 2),IR(56919, 5),IR(1, 0)}, // powr in opencl_std_100
    {51,IR(36, 2),IR(56924, 10),IR(1, 0)}, // remainder in opencl_std_100
    {52,IR(33, 3),IR(56934, 7),IR(1, 0)}, // remquo in opencl_std_100
    {53,IR(10, 1),IR(56941, 5),IR(1, 0)}, // rint in opencl_std_100
    {54,IR(36, 2),IR(56946, 6),IR(1, 0)}, // rootn in opencl_std_100
    {55,IR(10, 1),IR(56952, 6),IR(1, 0)}, // round in opencl_std_100
    {56,IR(10, 1),IR(56958, 6),IR(1, 0)}, // rsqrt in opencl_std_100
    {57,IR(10, 1),IR(56964, 4),IR(1, 0)}, // sin in opencl_std_100
    {58,IR(36, 2),IR(56968, 7),IR(1, 0)}, // sincos in opencl_std_100
    {59,IR(10, 1),IR(56975, 5),IR(1, 0)}, // sinh in opencl_std_100
    {60,IR(10, 1),IR(56980, 6),IR(1, 0)}, // sinpi in opencl_std_100
    {61,IR(10, 1),IR(56986, 5),IR(1, 0)}, // sqrt in opencl_std_100
    {62,IR(10, 1),IR(56991, 4),IR(1, 0)}, // tan in opencl_std_100
    {63,IR(10, 1),IR(56995, 5),IR(1, 0)}, // tanh in opencl_std_100
    {64,IR(10, 1),IR(57000, 6),IR(1, 0)}, // tanpi in opencl_std_100
    {65,IR(10, 1),IR(57006, 7),IR(1, 0)}, // tgamma in opencl_std_100
    {66,IR(10, 1),IR(57013, 6),IR(1, 0)}, // trunc in opencl_std_100
    {67,IR(10, 1),IR(57019, 9),IR(1, 0)}, // half_cos in opencl_std_100
    {68,IR(36, 2),IR(57028, 12),IR(1, 0)}, // half_divide in opencl_std_100
    {69,IR(10, 1),IR(57040, 9),IR(1, 0)}, // half_exp in opencl_std_100
    {70,IR(10, 1),IR(57049, 10),IR(1, 0)}, // half_exp2 in opencl_std_100
    {71,IR(10, 1),IR(57059, 11),IR(1, 0)}, // half_exp10 in opencl_std_100
    {72,IR(10, 1),IR(57070, 9),IR(1, 0)}, // half_log in opencl_std_100
    {73,IR(10, 1),IR(57079, 10),IR(1, 0)}, // half_log2 in opencl_std_100
    {74,IR(10, 1),IR(57089, 11),IR(1, 0)}, // half_log10 in opencl_std_100
    {75,IR(36, 2),IR(57100, 10),IR(1, 0)}, // half_powr in opencl_std_100
    {76,IR(10, 1),IR(57110, 11),IR(1, 0)}, // half_recip in opencl_std_100
    {77,IR(10, 1),IR(57121, 11),IR(1, 0)}, // half_rsqrt in opencl_std_100
    {78,IR(10, 1),IR(57132, 9),IR(1, 0)}, // half_sin in opencl_std_100
    {79,IR(10, 1),IR(57141, 10),IR(1, 0)}, // half_sqrt in opencl_std_100
    {80,IR(10, 1),IR(57151, 9),IR(1, 0)}, // half_tan in opencl_std_100
    {81,IR(10, 1),IR(57160, 11),IR(1, 0)}, // native_cos in opencl_std_100
    {82,IR(36, 2),IR(57171, 14),IR(1, 0)}, // native_divide in opencl_std_100
    {83,IR(10, 1),IR(57185, 11),IR(1, 0)}, // native_exp in opencl_std_100
    {84,IR(10, 1),IR(57196, 12),IR(1, 0)}, // native_exp2 in opencl_std_100
    {85,IR(10, 1),IR(57208, 13),IR(1, 0)}, // native_exp10 in opencl_std_100
    {86,IR(10, 1),IR(57221, 11),IR(1, 0)}, // native_log in opencl_std_100
    {87,IR(10, 1),IR(57232, 12),IR(1, 0)}, // native_log2 in opencl_std_100
    {88,IR(10, 1),IR(57244, 13),IR(1, 0)}, // native_log10 in opencl_std_100
    {89,IR(36, 2),IR(57257, 12),IR(1, 0)}, // native_powr in opencl_std_100
    {90,IR(10, 1),IR(57269, 13),IR(1, 0)}, // native_recip in opencl_std_100
    {91,IR(10, 1),IR(57282, 13),IR(1, 0)}, // native_rsqrt in opencl_std_100
    {92,IR(10, 1),IR(57295, 11),IR(1, 0)}, // native_sin in opencl_std_100
    {93,IR(10, 1),IR(57306, 12),IR(1, 0)}, // native_sqrt in opencl_std_100
    {94,IR(10, 1),IR(57318, 11),IR(1, 0)}, // native_tan in opencl_std_100
    {95,IR(33, 3),IR(57329, 7),IR(1, 0)}, // fclamp in opencl_std_100
    {96,IR(10, 1),IR(57336, 8),IR(1, 0)}, // degrees in opencl_std_100
    {97,IR(36, 2),IR(57344, 12),IR(1, 0)}, // fmax_common in opencl_std_100
    {98,IR(36, 2),IR(57356, 12),IR(1, 0)}, // fmin_common in opencl_std_100
    {99,IR(33, 3),IR(57368, 4),IR(1, 0)}, // mix in opencl_std_100
    {100,IR(10, 1),IR(57372, 8),IR(1, 0)}, // radians in opencl_std_100
    {101,IR(36, 2),IR(57380, 5),IR(1, 0)}, // step in opencl_std_100
    {102,IR(33, 3),IR(57385, 11),IR(1, 0)}, // smoothstep in opencl_std_100
    {103,IR(10, 1),IR(57396, 5),IR(1, 0)}, // sign in opencl_std_100
    {104,IR(36, 2),IR(57401, 6),IR(1, 0)}, // cross in opencl_std_100
    {105,IR(36, 2),IR(57407, 9),IR(1, 0)}, // distance in opencl_std_100
    {106,IR(10, 1),IR(57416, 7),IR(1, 0)}, // length in opencl_std_100
    {107,IR(10, 1),IR(57423, 10),IR(1, 0)}, // normalize in opencl_std_100
    {108,IR(36, 2),IR(57433, 14),IR(1, 0)}, // fast_distance in opencl_std_100
    {109,IR(10, 1),IR(57447, 12),IR(1, 0)}, // fast_length in opencl_std_100
    {110,IR(10, 1),IR(57459, 15),IR(1, 0)}, // fast_normalize in opencl_std_100
    {141,IR(10, 1),IR(57474, 6),IR(1, 0)}, // s_abs in opencl_std_100
    {142,IR(36, 2),IR(57480, 11),IR(1, 0)}, // s_abs_diff in opencl_std_100
    {143,IR(36, 2),IR(57491, 10),IR(1, 0)}, // s_add_sat in opencl_std_100
    {144,IR(36, 2),IR(57501, 10),IR(1, 0)}, // u_add_sat in opencl_std_100
    {145,IR(36, 2),IR(57511, 7),IR(1, 0)}, // s_hadd in opencl_std_100
    {146,IR(36, 2),IR(57518, 7),IR(1, 0)}, // u_hadd in opencl_std_100
    {147,IR(36, 2),IR(57525, 8),IR(1, 0)}, // s_rhadd in opencl_std_100
    {148,IR(36, 2),IR(57533, 8),IR(1, 0)}, // u_rhadd in opencl_std_100
    {149,IR(33, 3),IR(57541, 8),IR(1, 0)}, // s_clamp in opencl_std_100
    {150,IR(33, 3),IR(57549, 8),IR(1, 0)}, // u_clamp in opencl_std_100
    {151,IR(10, 1),IR(57557, 4),IR(1, 0)}, // clz in opencl_std_100
    {152,IR(10, 1),IR(57561, 4),IR(1, 0)}, // ctz in opencl_std_100
    {153,IR(33, 3),IR(57565, 9),IR(1, 0)}, // s_mad_hi in opencl_std_100
    {154,IR(33, 3),IR(57574, 10),IR(1, 0)}, // u_mad_sat in opencl_std_100
    {155,IR(33, 3),IR(57584, 10),IR(1, 0)}, // s_mad_sat in opencl_std_100
    {156,IR(36, 2),IR(57594, 6),IR(1, 0)}, // s_max in opencl_std_100
    {157,IR(36, 2),IR(57600, 6),IR(1, 0)}, // u_max in opencl_std_100
    {158,IR(36, 2),IR(57606, 6),IR(1, 0)}, // s_min in opencl_std_100
    {159,IR(36, 2),IR(57612, 6),IR(1, 0)}, // u_min in opencl_std_100
    {160,IR(36, 2),IR(57618, 9),IR(1, 0)}, // s_mul_hi in opencl_std_100
    {161,IR(36, 2),IR(57627, 7),IR(1, 0)}, // rotate in opencl_std_100
    {162,IR(36, 2),IR(57634, 10),IR(1, 0)}, // s_sub_sat in opencl_std_100
    {163,IR(36, 2),IR(57644, 10),IR(1, 0)}, // u_sub_sat in opencl_std_100
    {164,IR(36, 2),IR(57654, 11),IR(1, 0)}, // u_upsample in opencl_std_100
    {165,IR(36, 2),IR(57665, 11),IR(1, 0)}, // s_upsample in opencl_std_100
    {166,IR(10, 1),IR(57676, 9),IR(1, 0)}, // popcount in opencl_std_100
    {167,IR(33, 3),IR(57685, 8),IR(1, 0)}, // s_mad24 in opencl_std_100
    {168,IR(33, 3),IR(57693, 8),IR(1, 0)}, // u_mad24 in opencl_std_100
    {169,IR(36, 2),IR(57701, 8),IR(1, 0)}, // s_mul24 in opencl_std_100
    {170,IR(36, 2),IR(57709, 8),IR(1, 0)}, // u_mul24 in opencl_std_100
    {171,IR(1144, 3),IR(57717, 7),IR(1, 0)}, // vloadn in opencl_std_100
    {172,IR(33, 3),IR(57724, 8),IR(1, 0)}, // vstoren in opencl_std_100
    {173,IR(36, 2),IR(57732, 11),IR(1, 0)}, // vload_half in opencl_std_100
    {174,IR(1144, 3),IR(57743, 12),IR(1, 0)}, // vload_halfn in opencl_std_100
    {175,IR(33, 3),IR(57755, 12),IR(1, 0)}, // vstore_half in opencl_std_100
    {176,IR(1147, 4),IR(57767, 14),IR(1, 0)}, // vstore_half_r in opencl_std_100
    {177,IR(33, 3),IR(57781, 13),IR(1, 0)}, // vstore_halfn in opencl_std_100
    {178,IR(1147, 4),IR(57794, 15),IR(1, 0)}, // vstore_halfn_r in opencl_std_100
    {179,IR(1144, 3),IR(57809, 13),IR(1, 0)}, // vloada_halfn in opencl_std_100
    {180,IR(33, 3),IR(57822, 14),IR(1, 0)}, // vstorea_halfn in opencl_std_100
    {181,IR(1147, 4),IR(57836, 16),IR(1, 0)}, // vstorea_halfn_r in opencl_std_100
    {182,IR(36, 2),IR(57852, 8),IR(1, 0)}, // shuffle in opencl_std_100
    {183,IR(33, 3),IR(57860, 9),IR(1, 0)}, // shuffle2 in opencl_std_100
    {184,IR(168, 2),IR(57869, 7),IR(1, 0)}, // printf in opencl_std_100
    {185,IR(36, 2),IR(57876, 9),IR(1, 0)}, // prefetch in opencl_std_100
    {186,IR(33, 3),IR(57885, 10),IR(1, 0)}, // bitselect in opencl_std_100
    {187,IR(33, 3),IR(57895, 7),IR(1, 0)}, // select in opencl_std_100
    {201,IR(10, 1),IR(57902, 6),IR(1, 0)}, // u_abs in opencl_std_100
    {202,IR(36, 2),IR(57908, 11),IR(1, 0)}, // u_abs_diff in opencl_std_100
    {203,IR(36, 2),IR(57919, 9),IR(1, 0)}, // u_mul_hi in opencl_std_100
    {204,IR(33, 3),IR(57928, 9),IR(1, 0)}, // u_mad_hi in opencl_std_100
    {1,IR(10, 1),IR(57937, 17),IR(1, 0)}, // CubeFaceIndexAMD in spv_amd_gcn_shader
    {2,IR(10, 1),IR(57954, 17),IR(1, 0)}, // CubeFaceCoordAMD in spv_amd_gcn_shader
    {3,IR(0, 0),IR(57971, 8),IR(1, 0)}, // TimeAMD in spv_amd_gcn_shader
    {1,IR(36, 2),IR(57979, 22),IR(1, 0)}, // SwizzleInvocationsAMD in spv_amd_shader_ballot
    {2,IR(36, 2),IR(58001, 28),IR(1, 0)}, // SwizzleInvocationsMaskedAMD in spv_amd_shader_ballot
    {3,IR(33, 3),IR(58029, 19),IR(1, 0)}, // WriteInvocationAMD in spv_amd_shader_ballot
    {4,IR(10, 1),IR(58048, 9),IR(1, 0)}, // MbcntAMD in spv_amd_shader_ballot
    {1,IR(36, 2),IR(58057, 23),IR(1, 0)}, // InterpolateAtVertexAMD in spv_amd_shader_explicit_vertex_parameter
    {1,IR(33, 3),IR(58080, 9),IR(1, 0)}, // FMin3AMD in spv_amd_shader_trinary_minmax
    {2,IR(33, 3),IR(58089, 9),IR(1, 0)}, // UMin3AMD in spv_amd_shader_trinary_minmax
    {3,IR(33, 3),IR(58098, 9),IR(1, 0)}, // SMin3AMD in spv_amd_shader_trinary_minmax
    {4,IR(33, 3),IR(58107, 9),IR(1, 0)}, // FMax3AMD in spv_amd_shader_trinary_minmax
    {5,IR(33, 3),IR(58116, 9),IR(1, 0)}, // UMax3AMD in spv_amd_shader_trinary_minmax
    {6,IR(33, 3),IR(58125, 9),IR(1, 0)}, // SMax3AMD in spv_amd_shader_trinary_minmax
    {7,IR(33, 3),IR(58134, 9),IR(1, 0)}, // FMid3AMD in spv_amd_shader_trinary_minmax
    {8,IR(33, 3),IR(58143, 9),IR(1, 0)}, // UMid3AMD in spv_amd_shader_trinary_minmax
    {9,IR(33, 3),IR(58152, 9),IR(1, 0)}, // SMid3AMD in spv_amd_shader_trinary_minmax
    {0,IR(33, 3),IR(58161, 7),IR(1, 0)}, // ARGMAX in tosa_001000_1
    {1,IR(516, 7),IR(58168, 11),IR(1, 0)}, // AVG_POOL2D in tosa_001000_1
    {2,IR(755, 10),IR(58179, 7),IR(1, 0)}, // CONV2D in tosa_001000_1
    {3,IR(755, 10),IR(58186, 7),IR(1, 0)}, // CONV3D in tosa_001000_1
    {4,IR(755, 10),IR(58193, 17),IR(1, 0)}, // DEPTHWISE_CONV2D in tosa_001000_1
    {5,IR(296, 4),IR(58210, 6),IR(1, 0)}, // FFT2D in tosa_001000_1
    {6,IR(296, 4),IR(58216, 7),IR(1, 0)}, // MATMUL in tosa_001000_1
    {7,IR(675, 5),IR(58223, 11),IR(1, 0)}, // MAX_POOL2D in tosa_001000_1
    {8,IR(36, 2),IR(58234, 7),IR(1, 0)}, // RFFT2D in tosa_001000_1
    {9,IR(765, 9),IR(58241, 17),IR(1, 0)}, // TRANSPOSE_CONV2D in tosa_001000_1
    {10,IR(296, 4),IR(58258, 6),IR(1, 0)}, // CLAMP in tosa_001000_1
    {11,IR(10, 1),IR(58264, 4),IR(1, 0)}, // ERF in tosa_001000_1
    {12,IR(10, 1),IR(58268, 8),IR(1, 0)}, // SIGMOID in tosa_001000_1
    {13,IR(10, 1),IR(58276, 5),IR(1, 0)}, // TANH in tosa_001000_1
    {14,IR(36, 2),IR(58281, 4),IR(1, 0)}, // ADD in tosa_001000_1
    {15,IR(33, 3),IR(58285, 23),IR(1, 0)}, // ARITHMETIC_RIGHT_SHIFT in tosa_001000_1
    {16,IR(36, 2),IR(58308, 12),IR(1, 0)}, // BITWISE_AND in tosa_001000_1
    {17,IR(36, 2),IR(58320, 11),IR(1, 0)}, // BITWISE_OR in tosa_001000_1
    {18,IR(36, 2),IR(58331, 12),IR(1, 0)}, // BITWISE_XOR in tosa_001000_1
    {19,IR(36, 2),IR(58343, 7),IR(1, 0)}, // INTDIV in tosa_001000_1
    {20,IR(36, 2),IR(58350, 12),IR(1, 0)}, // LOGICAL_AND in tosa_001000_1
    {21,IR(36, 2),IR(58362, 19),IR(1, 0)}, // LOGICAL_LEFT_SHIFT in tosa_001000_1
    {22,IR(36, 2),IR(58381, 20),IR(1, 0)}, // LOGICAL_RIGHT_SHIFT in tosa_001000_1
    {23,IR(36, 2),IR(58401, 11),IR(1, 0)}, // LOGICAL_OR in tosa_001000_1
    {24,IR(36, 2),IR(58412, 12),IR(1, 0)}, // LOGICAL_XOR in tosa_001000_1
    {25,IR(33, 3),IR(58424, 8),IR(1, 0)}, // MAXIMUM in tosa_001000_1
    {26,IR(33, 3),IR(58432, 8),IR(1, 0)}, // MINIMUM in tosa_001000_1
    {27,IR(33, 3),IR(58440, 4),IR(1, 0)}, // MUL in tosa_001000_1
    {28,IR(36, 2),IR(58444, 4),IR(1, 0)}, // POW in tosa_001000_1
    {29,IR(36, 2),IR(58448, 4),IR(1, 0)}, // SUB in tosa_001000_1
    {30,IR(36, 2),IR(58452, 6),IR(1, 0)}, // TABLE in tosa_001000_1
    {31,IR(10, 1),IR(58458, 4),IR(1, 0)}, // ABS in tosa_001000_1
    {32,IR(10, 1),IR(58462, 12),IR(1, 0)}, // BITWISE_NOT in tosa_001000_1
    {33,IR(10, 1),IR(58474, 5),IR(1, 0)}, // CEIL in tosa_001000_1
    {34,IR(10, 1),IR(58479, 4),IR(1, 0)}, // CLZ in tosa_001000_1
    {35,IR(10, 1),IR(58483, 4),IR(1, 0)}, // COS in tosa_001000_1
    {36,IR(10, 1),IR(58487, 4),IR(1, 0)}, // EXP in tosa_001000_1
    {37,IR(10, 1),IR(58491, 6),IR(1, 0)}, // FLOOR in tosa_001000_1
    {38,IR(10, 1),IR(58497, 4),IR(1, 0)}, // LOG in tosa_001000_1
    {39,IR(10, 1),IR(58501, 12),IR(1, 0)}, // LOGICAL_NOT in tosa_001000_1
    {40,IR(33, 3),IR(58513, 7),IR(1, 0)}, // NEGATE in tosa_001000_1
    {41,IR(10, 1),IR(58520, 11),IR(1, 0)}, // RECIPROCAL in tosa_001000_1
    {42,IR(10, 1),IR(58531, 6),IR(1, 0)}, // RSQRT in tosa_001000_1
    {43,IR(10, 1),IR(58537, 4),IR(1, 0)}, // SIN in tosa_001000_1
    {44,IR(33, 3),IR(58541, 7),IR(1, 0)}, // SELECT in tosa_001000_1
    {45,IR(36, 2),IR(58548, 6),IR(1, 0)}, // EQUAL in tosa_001000_1
    {46,IR(36, 2),IR(58554, 8),IR(1, 0)}, // GREATER in tosa_001000_1
    {47,IR(36, 2),IR(58562, 14),IR(1, 0)}, // GREATER_EQUAL in tosa_001000_1
    {48,IR(36, 2),IR(58576, 11),IR(1, 0)}, // REDUCE_ALL in tosa_001000_1
    {49,IR(36, 2),IR(58587, 11),IR(1, 0)}, // REDUCE_ANY in tosa_001000_1
    {50,IR(33, 3),IR(58598, 11),IR(1, 0)}, // REDUCE_MAX in tosa_001000_1
    {51,IR(33, 3),IR(58609, 11),IR(1, 0)}, // REDUCE_MIN in tosa_001000_1
    {52,IR(36, 2),IR(58620, 15),IR(1, 0)}, // REDUCE_PRODUCT in tosa_001000_1
    {53,IR(36, 2),IR(58635, 11),IR(1, 0)}, // REDUCE_SUM in tosa_001000_1
    {54,IR(168, 2),IR(58646, 7),IR(1, 0)}, // CONCAT in tosa_001000_1
    {55,IR(33, 3),IR(58653, 4),IR(1, 0)}, // PAD in tosa_001000_1
    {56,IR(36, 2),IR(58657, 8),IR(1, 0)}, // RESHAPE in tosa_001000_1
    {57,IR(36, 2),IR(58665, 8),IR(1, 0)}, // REVERSE in tosa_001000_1
    {58,IR(33, 3),IR(58673, 6),IR(1, 0)}, // SLICE in tosa_001000_1
    {59,IR(36, 2),IR(58679, 5),IR(1, 0)}, // TILE in tosa_001000_1
    {60,IR(36, 2),IR(58684, 10),IR(1, 0)}, // TRANSPOSE in tosa_001000_1
    {61,IR(36, 2),IR(58694, 7),IR(1, 0)}, // GATHER in tosa_001000_1
    {62,IR(33, 3),IR(58701, 8),IR(1, 0)}, // SCATTER in tosa_001000_1
    {63,IR(675, 5),IR(58709, 7),IR(1, 0)}, // RESIZE in tosa_001000_1
    {64,IR(10, 1),IR(58716, 5),IR(1, 0)}, // CAST in tosa_001000_1
    {65,IR(755, 10),IR(58721, 8),IR(1, 0)}, // RESCALE in tosa_001000_1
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
    {IR(53294, 5), 0}, // CALL in arm_experimental_ml_operations
    {IR(53299, 8), 1}, // MIN_SAD in arm_motion_engine_100
    {IR(53307, 13), 2}, // MIN_SAD_COST in arm_motion_engine_100
    {IR(53320, 8), 3}, // RAW_SAD in arm_motion_engine_100
    {IR(53342, 21), 5}, // DebugCompilationUnit in debuginfo
    {IR(54069, 13), 32}, // DebugDeclare in debuginfo
    {IR(54141, 16), 35}, // DebugExpression in debuginfo
    {IR(53885, 14), 24}, // DebugFunction in debuginfo
    {IR(53860, 25), 23}, // DebugFunctionDeclaration in debuginfo
    {IR(53840, 20), 22}, // DebugGlobalVariable in debuginfo
    {IR(53328, 14), 4}, // DebugInfoNone in debuginfo
    {IR(53972, 15), 29}, // DebugInlinedAt in debuginfo
    {IR(54048, 21), 31}, // DebugInlinedVariable in debuginfo
    {IR(53899, 18), 25}, // DebugLexicalBlock in debuginfo
    {IR(53917, 31), 26}, // DebugLexicalBlockDiscriminator in debuginfo
    {IR(54029, 19), 30}, // DebugLocalVariable in debuginfo
    {IR(54157, 14), 36}, // DebugMacroDef in debuginfo
    {IR(54171, 16), 37}, // DebugMacroUndef in debuginfo
    {IR(53959, 13), 28}, // DebugNoScope in debuginfo
    {IR(54126, 15), 34}, // DebugOperation in debuginfo
    {IR(53948, 11), 27}, // DebugScope in debuginfo
    {IR(53538, 15), 9}, // DebugTypeArray in debuginfo
    {IR(53415, 15), 6}, // DebugTypeBasic in debuginfo
    {IR(53652, 19), 14}, // DebugTypeComposite in debuginfo
    {IR(53600, 14), 13}, // DebugTypeEnum in debuginfo
    {IR(53582, 18), 12}, // DebugTypeFunction in debuginfo
    {IR(53687, 21), 16}, // DebugTypeInheritance in debuginfo
    {IR(53671, 16), 15}, // DebugTypeMember in debuginfo
    {IR(53464, 17), 7}, // DebugTypePointer in debuginfo
    {IR(53708, 21), 17}, // DebugTypePtrToMember in debuginfo
    {IR(53519, 19), 8}, // DebugTypeQualifier in debuginfo
    {IR(53729, 18), 18}, // DebugTypeTemplate in debuginfo
    {IR(53747, 27), 19}, // DebugTypeTemplateParameter in debuginfo
    {IR(53809, 31), 21}, // DebugTypeTemplateParameterPack in debuginfo
    {IR(53774, 35), 20}, // DebugTypeTemplateTemplateParameter in debuginfo
    {IR(53553, 16), 10}, // DebugTypeVector in debuginfo
    {IR(53569, 13), 11}, // DebugTypedef in debuginfo
    {IR(54082, 11), 33}, // DebugValue in debuginfo
    {IR(54281, 5), 54}, // Acos in glsl_std_450
    {IR(54312, 6), 60}, // Acosh in glsl_std_450
    {IR(54276, 5), 53}, // Asin in glsl_std_450
    {IR(54306, 6), 59}, // Asinh in glsl_std_450
    {IR(54286, 5), 55}, // Atan in glsl_std_450
    {IR(54324, 6), 62}, // Atan2 in glsl_std_450
    {IR(54318, 6), 61}, // Atanh in glsl_std_450
    {IR(54237, 5), 46}, // Ceil in glsl_std_450
    {IR(54268, 4), 51}, // Cos in glsl_std_450
    {IR(54296, 5), 57}, // Cosh in glsl_std_450
    {IR(54708, 6), 105}, // Cross in glsl_std_450
    {IR(54256, 8), 49}, // Degrees in glsl_std_450
    {IR(54369, 12), 70}, // Determinant in glsl_std_450
    {IR(54699, 9), 104}, // Distance in glsl_std_450
    {IR(54334, 4), 64}, // Exp in glsl_std_450
    {IR(54342, 5), 66}, // Exp2 in glsl_std_450
    {IR(54209, 5), 41}, // FAbs in glsl_std_450
    {IR(54441, 7), 80}, // FClamp in glsl_std_450
    {IR(54426, 5), 77}, // FMax in glsl_std_450
    {IR(54411, 5), 74}, // FMin in glsl_std_450
    {IR(54462, 5), 83}, // FMix in glsl_std_450
    {IR(54219, 6), 43}, // FSign in glsl_std_450
    {IR(54724, 12), 107}, // FaceForward in glsl_std_450
    {IR(54752, 9), 110}, // FindILsb in glsl_std_450
    {IR(54761, 9), 111}, // FindSMsb in glsl_std_450
    {IR(54770, 9), 112}, // FindUMsb in glsl_std_450
    {IR(54231, 6), 45}, // Floor in glsl_std_450
    {IR(54488, 4), 87}, // Fma in glsl_std_450
    {IR(54242, 6), 47}, // Fract in glsl_std_450
    {IR(54492, 6), 88}, // Frexp in glsl_std_450
    {IR(54498, 12), 89}, // FrexpStruct in glsl_std_450
    {IR(54467, 5), 84}, // IMix in glsl_std_450
    {IR(54779, 22), 113}, // InterpolateAtCentroid in glsl_std_450
    {IR(54821, 20), 115}, // InterpolateAtOffset in glsl_std_450
    {IR(54801, 20), 114}, // InterpolateAtSample in glsl_std_450
    {IR(54357, 12), 69}, // InverseSqrt in glsl_std_450
    {IR(54510, 6), 90}, // Ldexp in glsl_std_450
    {IR(54692, 7), 103}, // Length in glsl_std_450
    {IR(54338, 4), 65}, // Log in glsl_std_450
    {IR(54347, 5), 67}, // Log2 in glsl_std_450
    {IR(54381, 14), 71}, // MatrixInverse in glsl_std_450
    {IR(54395, 5), 72}, // Modf in glsl_std_450
    {IR(54400, 11), 73}, // ModfStruct in glsl_std_450
    {IR(54851, 7), 118}, // NClamp in glsl_std_450
    {IR(54846, 5), 117}, // NMax in glsl_std_450
    {IR(54841, 5), 116}, // NMin in glsl_std_450
    {IR(54714, 10), 106}, // Normalize in glsl_std_450
    {IR(54583, 15), 96}, // PackDouble2x32 in glsl_std_450
    {IR(54570, 13), 95}, // PackHalf2x16 in glsl_std_450
    {IR(54542, 14), 93}, // PackSnorm2x16 in glsl_std_450
    {IR(54516, 13), 91}, // PackSnorm4x8 in glsl_std_450
    {IR(54556, 14), 94}, // PackUnorm2x16 in glsl_std_450
    {IR(54529, 13), 92}, // PackUnorm4x8 in glsl_std_450
    {IR(54330, 4), 63}, // Pow in glsl_std_450
    {IR(54248, 8), 48}, // Radians in glsl_std_450
    {IR(54736, 8), 108}, // Reflect in glsl_std_450
    {IR(54744, 8), 109}, // Refract in glsl_std_450
    {IR(54187, 6), 38}, // Round in glsl_std_450
    {IR(54193, 10), 39}, // RoundEven in glsl_std_450
    {IR(54214, 5), 42}, // SAbs in glsl_std_450
    {IR(54455, 7), 82}, // SClamp in glsl_std_450
    {IR(54436, 5), 79}, // SMax in glsl_std_450
    {IR(54421, 5), 76}, // SMin in glsl_std_450
    {IR(54225, 6), 44}, // SSign in glsl_std_450
    {IR(54264, 4), 50}, // Sin in glsl_std_450
    {IR(54291, 5), 56}, // Sinh in glsl_std_450
    {IR(54477, 11), 86}, // SmoothStep in glsl_std_450
    {IR(54352, 5), 68}, // Sqrt in glsl_std_450
    {IR(54472, 5), 85}, // Step in glsl_std_450
    {IR(54272, 4), 52}, // Tan in glsl_std_450
    {IR(54301, 5), 58}, // Tanh in glsl_std_450
    {IR(54203, 6), 40}, // Trunc in glsl_std_450
    {IR(54448, 7), 81}, // UClamp in glsl_std_450
    {IR(54431, 5), 78}, // UMax in glsl_std_450
    {IR(54416, 5), 75}, // UMin in glsl_std_450
    {IR(54675, 17), 102}, // UnpackDouble2x32 in glsl_std_450
    {IR(54630, 15), 99}, // UnpackHalf2x16 in glsl_std_450
    {IR(54598, 16), 97}, // UnpackSnorm2x16 in glsl_std_450
    {IR(54645, 15), 100}, // UnpackSnorm4x8 in glsl_std_450
    {IR(54614, 16), 98}, // UnpackUnorm2x16 in glsl_std_450
    {IR(54660, 15), 101}, // UnpackUnorm4x8 in glsl_std_450
    {IR(54858, 13), 120}, // ArgumentInfo in nonsemantic_clspvreflection
    {IR(54953, 24), 125}, // ArgumentPodPushConstant in nonsemantic_clspvreflection
    {IR(54909, 25), 123}, // ArgumentPodStorageBuffer in nonsemantic_clspvreflection
    {IR(54934, 19), 124}, // ArgumentPodUniform in nonsemantic_clspvreflection
    {IR(55387, 28), 144}, // ArgumentPointerPushConstant in nonsemantic_clspvreflection
    {IR(55415, 23), 145}, // ArgumentPointerUniform in nonsemantic_clspvreflection
    {IR(54977, 21), 126}, // ArgumentSampledImage in nonsemantic_clspvreflection
    {IR(55019, 16), 128}, // ArgumentSampler in nonsemantic_clspvreflection
    {IR(54871, 22), 121}, // ArgumentStorageBuffer in nonsemantic_clspvreflection
    {IR(54998, 21), 127}, // ArgumentStorageImage in nonsemantic_clspvreflection
    {IR(55675, 27), 152}, // ArgumentStorageTexelBuffer in nonsemantic_clspvreflection
    {IR(54893, 16), 122}, // ArgumentUniform in nonsemantic_clspvreflection
    {IR(55702, 27), 153}, // ArgumentUniformTexelBuffer in nonsemantic_clspvreflection
    {IR(55035, 18), 129}, // ArgumentWorkgroup in nonsemantic_clspvreflection
    {IR(55729, 32), 154}, // ConstantDataPointerPushConstant in nonsemantic_clspvreflection
    {IR(55283, 26), 139}, // ConstantDataStorageBuffer in nonsemantic_clspvreflection
    {IR(55309, 20), 140}, // ConstantDataUniform in nonsemantic_clspvreflection
    {IR(55553, 45), 149}, // ImageArgumentInfoChannelDataTypePushConstant in nonsemantic_clspvreflection
    {IR(55635, 40), 151}, // ImageArgumentInfoChannelDataTypeUniform in nonsemantic_clspvreflection
    {IR(55511, 42), 148}, // ImageArgumentInfoChannelOrderPushConstant in nonsemantic_clspvreflection
    {IR(55598, 37), 150}, // ImageArgumentInfoChannelOrderUniform in nonsemantic_clspvreflection
    {IR(6112, 7), 119}, // Kernel in nonsemantic_clspvreflection
    {IR(9729, 15), 141}, // LiteralSampler in nonsemantic_clspvreflection
    {IR(55870, 34), 159}, // NormalizedSamplerMaskPushConstant in nonsemantic_clspvreflection
    {IR(55838, 32), 158}, // PrintfBufferPointerPushConstant in nonsemantic_clspvreflection
    {IR(55812, 26), 157}, // PrintfBufferStorageBuffer in nonsemantic_clspvreflection
    {IR(55801, 11), 156}, // PrintfInfo in nonsemantic_clspvreflection
    {IR(55761, 40), 155}, // ProgramScopeVariablePointerPushConstant in nonsemantic_clspvreflection
    {IR(55473, 38), 147}, // ProgramScopeVariablePointerRelocation in nonsemantic_clspvreflection
    {IR(55438, 35), 146}, // ProgramScopeVariablesStorageBuffer in nonsemantic_clspvreflection
    {IR(55329, 30), 142}, // PropertyRequiredWorkgroupSize in nonsemantic_clspvreflection
    {IR(55149, 30), 134}, // PushConstantEnqueuedLocalSize in nonsemantic_clspvreflection
    {IR(55124, 25), 133}, // PushConstantGlobalOffset in nonsemantic_clspvreflection
    {IR(55179, 23), 135}, // PushConstantGlobalSize in nonsemantic_clspvreflection
    {IR(55227, 26), 137}, // PushConstantNumWorkgroups in nonsemantic_clspvreflection
    {IR(55253, 30), 138}, // PushConstantRegionGroupOffset in nonsemantic_clspvreflection
    {IR(55202, 25), 136}, // PushConstantRegionOffset in nonsemantic_clspvreflection
    {IR(55079, 25), 131}, // SpecConstantGlobalOffset in nonsemantic_clspvreflection
    {IR(55359, 28), 143}, // SpecConstantSubgroupMaxSize in nonsemantic_clspvreflection
    {IR(55104, 20), 132}, // SpecConstantWorkDim in nonsemantic_clspvreflection
    {IR(55053, 26), 130}, // SpecConstantWorkgroupSize in nonsemantic_clspvreflection
    {IR(55904, 22), 160}, // WorkgroupVariableSize in nonsemantic_clspvreflection
    {IR(55926, 12), 161}, // DebugPrintf in nonsemantic_debugprintf
    {IR(55938, 11), 162}, // DebugGraph in nonsemantic_graph_debuginfo
    {IR(54126, 15), 163}, // DebugOperation in nonsemantic_graph_debuginfo
    {IR(55949, 12), 164}, // DebugTensor in nonsemantic_graph_debuginfo
    {IR(56060, 21), 205}, // DebugBuildIdentifier in nonsemantic_shader_debuginfo
    {IR(53342, 21), 166}, // DebugCompilationUnit in nonsemantic_shader_debuginfo
    {IR(54069, 13), 193}, // DebugDeclare in nonsemantic_shader_debuginfo
    {IR(56098, 16), 207}, // DebugEntryPoint in nonsemantic_shader_debuginfo
    {IR(54141, 16), 196}, // DebugExpression in nonsemantic_shader_debuginfo
    {IR(53885, 14), 185}, // DebugFunction in nonsemantic_shader_debuginfo
    {IR(53860, 25), 184}, // DebugFunctionDeclaration in nonsemantic_shader_debuginfo
    {IR(55993, 24), 201}, // DebugFunctionDefinition in nonsemantic_shader_debuginfo
    {IR(53840, 20), 183}, // DebugGlobalVariable in nonsemantic_shader_debuginfo
    {IR(55961, 20), 199}, // DebugImportedEntity in nonsemantic_shader_debuginfo
    {IR(53328, 14), 165}, // DebugInfoNone in nonsemantic_shader_debuginfo
    {IR(53972, 15), 190}, // DebugInlinedAt in nonsemantic_shader_debuginfo
    {IR(54048, 21), 192}, // DebugInlinedVariable in nonsemantic_shader_debuginfo
    {IR(53899, 18), 186}, // DebugLexicalBlock in nonsemantic_shader_debuginfo
    {IR(53917, 31), 187}, // DebugLexicalBlockDiscriminator in nonsemantic_shader_debuginfo
    {IR(56038, 10), 203}, // DebugLine in nonsemantic_shader_debuginfo
    {IR(54029, 19), 191}, // DebugLocalVariable in nonsemantic_shader_debuginfo
    {IR(54157, 14), 197}, // DebugMacroDef in nonsemantic_shader_debuginfo
    {IR(54171, 16), 198}, // DebugMacroUndef in nonsemantic_shader_debuginfo
    {IR(56048, 12), 204}, // DebugNoLine in nonsemantic_shader_debuginfo
    {IR(53959, 13), 189}, // DebugNoScope in nonsemantic_shader_debuginfo
    {IR(54126, 15), 195}, // DebugOperation in nonsemantic_shader_debuginfo
    {IR(53948, 11), 188}, // DebugScope in nonsemantic_shader_debuginfo
    {IR(55981, 12), 200}, // DebugSource in nonsemantic_shader_debuginfo
    {IR(56017, 21), 202}, // DebugSourceContinued in nonsemantic_shader_debuginfo
    {IR(56081, 17), 206}, // DebugStoragePath in nonsemantic_shader_debuginfo
    {IR(53538, 15), 170}, // DebugTypeArray in nonsemantic_shader_debuginfo
    {IR(53415, 15), 167}, // DebugTypeBasic in nonsemantic_shader_debuginfo
    {IR(53652, 19), 175}, // DebugTypeComposite in nonsemantic_shader_debuginfo
    {IR(56151, 30), 210}, // DebugTypeCooperativeMatrixKHR in nonsemantic_shader_debuginfo
    {IR(53600, 14), 174}, // DebugTypeEnum in nonsemantic_shader_debuginfo
    {IR(53582, 18), 173}, // DebugTypeFunction in nonsemantic_shader_debuginfo
    {IR(53687, 21), 177}, // DebugTypeInheritance in nonsemantic_shader_debuginfo
    {IR(56114, 16), 208}, // DebugTypeMatrix in nonsemantic_shader_debuginfo
    {IR(53671, 16), 176}, // DebugTypeMember in nonsemantic_shader_debuginfo
    {IR(53464, 17), 168}, // DebugTypePointer in nonsemantic_shader_debuginfo
    {IR(53708, 21), 178}, // DebugTypePtrToMember in nonsemantic_shader_debuginfo
    {IR(53519, 19), 169}, // DebugTypeQualifier in nonsemantic_shader_debuginfo
    {IR(53729, 18), 179}, // DebugTypeTemplate in nonsemantic_shader_debuginfo
    {IR(53747, 27), 180}, // DebugTypeTemplateParameter in nonsemantic_shader_debuginfo
    {IR(53809, 31), 182}, // DebugTypeTemplateParameterPack in nonsemantic_shader_debuginfo
    {IR(53774, 35), 181}, // DebugTypeTemplateTemplateParameter in nonsemantic_shader_debuginfo
    {IR(53553, 16), 171}, // DebugTypeVector in nonsemantic_shader_debuginfo
    {IR(56130, 21), 209}, // DebugTypeVectorIdEXT in nonsemantic_shader_debuginfo
    {IR(53569, 13), 172}, // DebugTypedef in nonsemantic_shader_debuginfo
    {IR(54082, 11), 194}, // DebugValue in nonsemantic_shader_debuginfo
    {IR(56181, 14), 211}, // Configuration in nonsemantic_vkspreflection
    {IR(56257, 20), 216}, // DescriptorSetBuffer in nonsemantic_vkspreflection
    {IR(56277, 19), 217}, // DescriptorSetImage in nonsemantic_vkspreflection
    {IR(56296, 21), 218}, // DescriptorSetSampler in nonsemantic_vkspreflection
    {IR(56220, 14), 214}, // PushConstants in nonsemantic_vkspreflection
    {IR(56234, 23), 215}, // SpecializationMapEntry in nonsemantic_vkspreflection
    {IR(56195, 13), 212}, // StartCounter in nonsemantic_vkspreflection
    {IR(56208, 12), 213}, // StopCounter in nonsemantic_vkspreflection
    {IR(53342, 21), 220}, // DebugCompilationUnit in opencl_debuginfo_100
    {IR(54069, 13), 247}, // DebugDeclare in opencl_debuginfo_100
    {IR(54141, 16), 250}, // DebugExpression in opencl_debuginfo_100
    {IR(53885, 14), 239}, // DebugFunction in opencl_debuginfo_100
    {IR(53860, 25), 238}, // DebugFunctionDeclaration in opencl_debuginfo_100
    {IR(53840, 20), 237}, // DebugGlobalVariable in opencl_debuginfo_100
    {IR(55961, 20), 253}, // DebugImportedEntity in opencl_debuginfo_100
    {IR(53328, 14), 219}, // DebugInfoNone in opencl_debuginfo_100
    {IR(53972, 15), 244}, // DebugInlinedAt in opencl_debuginfo_100
    {IR(54048, 21), 246}, // DebugInlinedVariable in opencl_debuginfo_100
    {IR(53899, 18), 240}, // DebugLexicalBlock in opencl_debuginfo_100
    {IR(53917, 31), 241}, // DebugLexicalBlockDiscriminator in opencl_debuginfo_100
    {IR(54029, 19), 245}, // DebugLocalVariable in opencl_debuginfo_100
    {IR(54157, 14), 251}, // DebugMacroDef in opencl_debuginfo_100
    {IR(54171, 16), 252}, // DebugMacroUndef in opencl_debuginfo_100
    {IR(56617, 17), 255}, // DebugModuleINTEL in opencl_debuginfo_100
    {IR(53959, 13), 243}, // DebugNoScope in opencl_debuginfo_100
    {IR(54126, 15), 249}, // DebugOperation in opencl_debuginfo_100
    {IR(53948, 11), 242}, // DebugScope in opencl_debuginfo_100
    {IR(55981, 12), 254}, // DebugSource in opencl_debuginfo_100
    {IR(53538, 15), 224}, // DebugTypeArray in opencl_debuginfo_100
    {IR(53415, 15), 221}, // DebugTypeBasic in opencl_debuginfo_100
    {IR(53652, 19), 229}, // DebugTypeComposite in opencl_debuginfo_100
    {IR(53600, 14), 228}, // DebugTypeEnum in opencl_debuginfo_100
    {IR(53582, 18), 227}, // DebugTypeFunction in opencl_debuginfo_100
    {IR(53687, 21), 231}, // DebugTypeInheritance in opencl_debuginfo_100
    {IR(53671, 16), 230}, // DebugTypeMember in opencl_debuginfo_100
    {IR(53464, 17), 222}, // DebugTypePointer in opencl_debuginfo_100
    {IR(53708, 21), 232}, // DebugTypePtrToMember in opencl_debuginfo_100
    {IR(53519, 19), 223}, // DebugTypeQualifier in opencl_debuginfo_100
    {IR(53729, 18), 233}, // DebugTypeTemplate in opencl_debuginfo_100
    {IR(53747, 27), 234}, // DebugTypeTemplateParameter in opencl_debuginfo_100
    {IR(53809, 31), 236}, // DebugTypeTemplateParameterPack in opencl_debuginfo_100
    {IR(53774, 35), 235}, // DebugTypeTemplateTemplateParameter in opencl_debuginfo_100
    {IR(53553, 16), 225}, // DebugTypeVector in opencl_debuginfo_100
    {IR(53569, 13), 226}, // DebugTypedef in opencl_debuginfo_100
    {IR(54082, 11), 248}, // DebugValue in opencl_debuginfo_100
    {IR(56634, 5), 256}, // acos in opencl_std_100
    {IR(56639, 6), 257}, // acosh in opencl_std_100
    {IR(56645, 7), 258}, // acospi in opencl_std_100
    {IR(56652, 5), 259}, // asin in opencl_std_100
    {IR(56657, 6), 260}, // asinh in opencl_std_100
    {IR(56663, 7), 261}, // asinpi in opencl_std_100
    {IR(56670, 5), 262}, // atan in opencl_std_100
    {IR(56675, 6), 263}, // atan2 in opencl_std_100
    {IR(56694, 8), 266}, // atan2pi in opencl_std_100
    {IR(56681, 6), 264}, // atanh in opencl_std_100
    {IR(56687, 7), 265}, // atanpi in opencl_std_100
    {IR(57885, 10), 412}, // bitselect in opencl_std_100
    {IR(56702, 5), 267}, // cbrt in opencl_std_100
    {IR(56707, 5), 268}, // ceil in opencl_std_100
    {IR(57557, 4), 377}, // clz in opencl_std_100
    {IR(56712, 9), 269}, // copysign in opencl_std_100
    {IR(56721, 4), 270}, // cos in opencl_std_100
    {IR(56725, 5), 271}, // cosh in opencl_std_100
    {IR(56730, 6), 272}, // cospi in opencl_std_100
    {IR(57401, 6), 360}, // cross in opencl_std_100
    {IR(57561, 4), 378}, // ctz in opencl_std_100
    {IR(57336, 8), 352}, // degrees in opencl_std_100
    {IR(57407, 9), 361}, // distance in opencl_std_100
    {IR(56741, 4), 274}, // erf in opencl_std_100
    {IR(56736, 5), 273}, // erfc in opencl_std_100
    {IR(56745, 4), 275}, // exp in opencl_std_100
    {IR(56754, 6), 277}, // exp10 in opencl_std_100
    {IR(56749, 5), 276}, // exp2 in opencl_std_100
    {IR(56760, 6), 278}, // expm1 in opencl_std_100
    {IR(56766, 5), 279}, // fabs in opencl_std_100
    {IR(57433, 14), 364}, // fast_distance in opencl_std_100
    {IR(57447, 12), 365}, // fast_length in opencl_std_100
    {IR(57459, 15), 366}, // fast_normalize in opencl_std_100
    {IR(57329, 7), 351}, // fclamp in opencl_std_100
    {IR(56771, 5), 280}, // fdim in opencl_std_100
    {IR(56776, 6), 281}, // floor in opencl_std_100
    {IR(56782, 4), 282}, // fma in opencl_std_100
    {IR(56786, 5), 283}, // fmax in opencl_std_100
    {IR(57344, 12), 353}, // fmax_common in opencl_std_100
    {IR(56791, 5), 284}, // fmin in opencl_std_100
    {IR(57356, 12), 354}, // fmin_common in opencl_std_100
    {IR(56796, 5), 285}, // fmod in opencl_std_100
    {IR(56801, 6), 286}, // fract in opencl_std_100
    {IR(56807, 6), 287}, // frexp in opencl_std_100
    {IR(57019, 9), 323}, // half_cos in opencl_std_100
    {IR(57028, 12), 324}, // half_divide in opencl_std_100
    {IR(57040, 9), 325}, // half_exp in opencl_std_100
    {IR(57059, 11), 327}, // half_exp10 in opencl_std_100
    {IR(57049, 10), 326}, // half_exp2 in opencl_std_100
    {IR(57070, 9), 328}, // half_log in opencl_std_100
    {IR(57089, 11), 330}, // half_log10 in opencl_std_100
    {IR(57079, 10), 329}, // half_log2 in opencl_std_100
    {IR(57100, 10), 331}, // half_powr in opencl_std_100
    {IR(57110, 11), 332}, // half_recip in opencl_std_100
    {IR(57121, 11), 333}, // half_rsqrt in opencl_std_100
    {IR(57132, 9), 334}, // half_sin in opencl_std_100
    {IR(57141, 10), 335}, // half_sqrt in opencl_std_100
    {IR(57151, 9), 336}, // half_tan in opencl_std_100
    {IR(56813, 6), 288}, // hypot in opencl_std_100
    {IR(56819, 6), 289}, // ilogb in opencl_std_100
    {IR(56825, 6), 290}, // ldexp in opencl_std_100
    {IR(57416, 7), 362}, // length in opencl_std_100
    {IR(56831, 7), 291}, // lgamma in opencl_std_100
    {IR(56838, 9), 292}, // lgamma_r in opencl_std_100
    {IR(56847, 4), 293}, // log in opencl_std_100
    {IR(56856, 6), 295}, // log10 in opencl_std_100
    {IR(56862, 6), 296}, // log1p in opencl_std_100
    {IR(56851, 5), 294}, // log2 in opencl_std_100
    {IR(56868, 5), 297}, // logb in opencl_std_100
    {IR(56873, 4), 298}, // mad in opencl_std_100
    {IR(56877, 7), 299}, // maxmag in opencl_std_100
    {IR(56884, 7), 300}, // minmag in opencl_std_100
    {IR(57368, 4), 355}, // mix in opencl_std_100
    {IR(56891, 5), 301}, // modf in opencl_std_100
    {IR(56896, 4), 302}, // nan in opencl_std_100
    {IR(57160, 11), 337}, // native_cos in opencl_std_100
    {IR(57171, 14), 338}, // native_divide in opencl_std_100
    {IR(57185, 11), 339}, // native_exp in opencl_std_100
    {IR(57208, 13), 341}, // native_exp10 in opencl_std_100
    {IR(57196, 12), 340}, // native_exp2 in opencl_std_100
    {IR(57221, 11), 342}, // native_log in opencl_std_100
    {IR(57244, 13), 344}, // native_log10 in opencl_std_100
    {IR(57232, 12), 343}, // native_log2 in opencl_std_100
    {IR(57257, 12), 345}, // native_powr in opencl_std_100
    {IR(57269, 13), 346}, // native_recip in opencl_std_100
    {IR(57282, 13), 347}, // native_rsqrt in opencl_std_100
    {IR(57295, 11), 348}, // native_sin in opencl_std_100
    {IR(57306, 12), 349}, // native_sqrt in opencl_std_100
    {IR(57318, 11), 350}, // native_tan in opencl_std_100
    {IR(56900, 10), 303}, // nextafter in opencl_std_100
    {IR(57423, 10), 363}, // normalize in opencl_std_100
    {IR(57676, 9), 392}, // popcount in opencl_std_100
    {IR(56910, 4), 304}, // pow in opencl_std_100
    {IR(56914, 5), 305}, // pown in opencl_std_100
    {IR(56919, 5), 306}, // powr in opencl_std_100
    {IR(57876, 9), 411}, // prefetch in opencl_std_100
    {IR(57869, 7), 410}, // printf in opencl_std_100
    {IR(57372, 8), 356}, // radians in opencl_std_100
    {IR(56924, 10), 307}, // remainder in opencl_std_100
    {IR(56934, 7), 308}, // remquo in opencl_std_100
    {IR(56941, 5), 309}, // rint in opencl_std_100
    {IR(56946, 6), 310}, // rootn in opencl_std_100
    {IR(57627, 7), 387}, // rotate in opencl_std_100
    {IR(56952, 6), 311}, // round in opencl_std_100
    {IR(56958, 6), 312}, // rsqrt in opencl_std_100
    {IR(57474, 6), 367}, // s_abs in opencl_std_100
    {IR(57480, 11), 368}, // s_abs_diff in opencl_std_100
    {IR(57491, 10), 369}, // s_add_sat in opencl_std_100
    {IR(57541, 8), 375}, // s_clamp in opencl_std_100
    {IR(57511, 7), 371}, // s_hadd in opencl_std_100
    {IR(57685, 8), 393}, // s_mad24 in opencl_std_100
    {IR(57565, 9), 379}, // s_mad_hi in opencl_std_100
    {IR(57584, 10), 381}, // s_mad_sat in opencl_std_100
    {IR(57594, 6), 382}, // s_max in opencl_std_100
    {IR(57606, 6), 384}, // s_min in opencl_std_100
    {IR(57701, 8), 395}, // s_mul24 in opencl_std_100
    {IR(57618, 9), 386}, // s_mul_hi in opencl_std_100
    {IR(57525, 8), 373}, // s_rhadd in opencl_std_100
    {IR(57634, 10), 388}, // s_sub_sat in opencl_std_100
    {IR(57665, 11), 391}, // s_upsample in opencl_std_100
    {IR(57895, 7), 413}, // select in opencl_std_100
    {IR(57852, 8), 408}, // shuffle in opencl_std_100
    {IR(57860, 9), 409}, // shuffle2 in opencl_std_100
    {IR(57396, 5), 359}, // sign in opencl_std_100
    {IR(56964, 4), 313}, // sin in opencl_std_100
    {IR(56968, 7), 314}, // sincos in opencl_std_100
    {IR(56975, 5), 315}, // sinh in opencl_std_100
    {IR(56980, 6), 316}, // sinpi in opencl_std_100
    {IR(57385, 11), 358}, // smoothstep in opencl_std_100
    {IR(56986, 5), 317}, // sqrt in opencl_std_100
    {IR(57380, 5), 357}, // step in opencl_std_100
    {IR(56991, 4), 318}, // tan in opencl_std_100
    {IR(56995, 5), 319}, // tanh in opencl_std_100
    {IR(57000, 6), 320}, // tanpi in opencl_std_100
    {IR(57006, 7), 321}, // tgamma in opencl_std_100
    {IR(57013, 6), 322}, // trunc in opencl_std_100
    {IR(57902, 6), 414}, // u_abs in opencl_std_100
    {IR(57908, 11), 415}, // u_abs_diff in opencl_std_100
    {IR(57501, 10), 370}, // u_add_sat in opencl_std_100
    {IR(57549, 8), 376}, // u_clamp in opencl_std_100
    {IR(57518, 7), 372}, // u_hadd in opencl_std_100
    {IR(57693, 8), 394}, // u_mad24 in opencl_std_100
    {IR(57928, 9), 417}, // u_mad_hi in opencl_std_100
    {IR(57574, 10), 380}, // u_mad_sat in opencl_std_100
    {IR(57600, 6), 383}, // u_max in opencl_std_100
    {IR(57612, 6), 385}, // u_min in opencl_std_100
    {IR(57709, 8), 396}, // u_mul24 in opencl_std_100
    {IR(57919, 9), 416}, // u_mul_hi in opencl_std_100
    {IR(57533, 8), 374}, // u_rhadd in opencl_std_100
    {IR(57644, 10), 389}, // u_sub_sat in opencl_std_100
    {IR(57654, 11), 390}, // u_upsample in opencl_std_100
    {IR(57732, 11), 399}, // vload_half in opencl_std_100
    {IR(57743, 12), 400}, // vload_halfn in opencl_std_100
    {IR(57809, 13), 405}, // vloada_halfn in opencl_std_100
    {IR(57717, 7), 397}, // vloadn in opencl_std_100
    {IR(57755, 12), 401}, // vstore_half in opencl_std_100
    {IR(57767, 14), 402}, // vstore_half_r in opencl_std_100
    {IR(57781, 13), 403}, // vstore_halfn in opencl_std_100
    {IR(57794, 15), 404}, // vstore_halfn_r in opencl_std_100
    {IR(57822, 14), 406}, // vstorea_halfn in opencl_std_100
    {IR(57836, 16), 407}, // vstorea_halfn_r in opencl_std_100
    {IR(57724, 8), 398}, // vstoren in opencl_std_100
    {IR(57954, 17), 419}, // CubeFaceCoordAMD in spv_amd_gcn_shader
    {IR(57937, 17), 418}, // CubeFaceIndexAMD in spv_amd_gcn_shader
    {IR(57971, 8), 420}, // TimeAMD in spv_amd_gcn_shader
    {IR(58048, 9), 424}, // MbcntAMD in spv_amd_shader_ballot
    {IR(57979, 22), 421}, // SwizzleInvocationsAMD in spv_amd_shader_ballot
    {IR(58001, 28), 422}, // SwizzleInvocationsMaskedAMD in spv_amd_shader_ballot
    {IR(58029, 19), 423}, // WriteInvocationAMD in spv_amd_shader_ballot
    {IR(58057, 23), 425}, // InterpolateAtVertexAMD in spv_amd_shader_explicit_vertex_parameter
    {IR(58107, 9), 429}, // FMax3AMD in spv_amd_shader_trinary_minmax
    {IR(58134, 9), 432}, // FMid3AMD in spv_amd_shader_trinary_minmax
    {IR(58080, 9), 426}, // FMin3AMD in spv_amd_shader_trinary_minmax
    {IR(58125, 9), 431}, // SMax3AMD in spv_amd_shader_trinary_minmax
    {IR(58152, 9), 434}, // SMid3AMD in spv_amd_shader_trinary_minmax
    {IR(58098, 9), 428}, // SMin3AMD in spv_amd_shader_trinary_minmax
    {IR(58116, 9), 430}, // UMax3AMD in spv_amd_shader_trinary_minmax
    {IR(58143, 9), 433}, // UMid3AMD in spv_amd_shader_trinary_minmax
    {IR(58089, 9), 427}, // UMin3AMD in spv_amd_shader_trinary_minmax
    {IR(58458, 4), 466}, // ABS in tosa_001000_1
    {IR(58281, 4), 449}, // ADD in tosa_001000_1
    {IR(58161, 7), 435}, // ARGMAX in tosa_001000_1
    {IR(58285, 23), 450}, // ARITHMETIC_RIGHT_SHIFT in tosa_001000_1
    {IR(58168, 11), 436}, // AVG_POOL2D in tosa_001000_1
    {IR(58308, 12), 451}, // BITWISE_AND in tosa_001000_1
    {IR(58462, 12), 467}, // BITWISE_NOT in tosa_001000_1
    {IR(58320, 11), 452}, // BITWISE_OR in tosa_001000_1
    {IR(58331, 12), 453}, // BITWISE_XOR in tosa_001000_1
    {IR(58716, 5), 499}, // CAST in tosa_001000_1
    {IR(58474, 5), 468}, // CEIL in tosa_001000_1
    {IR(58258, 6), 445}, // CLAMP in tosa_001000_1
    {IR(58479, 4), 469}, // CLZ in tosa_001000_1
    {IR(58646, 7), 489}, // CONCAT in tosa_001000_1
    {IR(58179, 7), 437}, // CONV2D in tosa_001000_1
    {IR(58186, 7), 438}, // CONV3D in tosa_001000_1
    {IR(58483, 4), 470}, // COS in tosa_001000_1
    {IR(58193, 17), 439}, // DEPTHWISE_CONV2D in tosa_001000_1
    {IR(58548, 6), 480}, // EQUAL in tosa_001000_1
    {IR(58264, 4), 446}, // ERF in tosa_001000_1
    {IR(58487, 4), 471}, // EXP in tosa_001000_1
    {IR(58210, 6), 440}, // FFT2D in tosa_001000_1
    {IR(58491, 6), 472}, // FLOOR in tosa_001000_1
    {IR(58694, 7), 496}, // GATHER in tosa_001000_1
    {IR(58554, 8), 481}, // GREATER in tosa_001000_1
    {IR(58562, 14), 482}, // GREATER_EQUAL in tosa_001000_1
    {IR(58343, 7), 454}, // INTDIV in tosa_001000_1
    {IR(58497, 4), 473}, // LOG in tosa_001000_1
    {IR(58350, 12), 455}, // LOGICAL_AND in tosa_001000_1
    {IR(58362, 19), 456}, // LOGICAL_LEFT_SHIFT in tosa_001000_1
    {IR(58501, 12), 474}, // LOGICAL_NOT in tosa_001000_1
    {IR(58401, 11), 458}, // LOGICAL_OR in tosa_001000_1
    {IR(58381, 20), 457}, // LOGICAL_RIGHT_SHIFT in tosa_001000_1
    {IR(58412, 12), 459}, // LOGICAL_XOR in tosa_001000_1
    {IR(58216, 7), 441}, // MATMUL in tosa_001000_1
    {IR(58424, 8), 460}, // MAXIMUM in tosa_001000_1
    {IR(58223, 11), 442}, // MAX_POOL2D in tosa_001000_1
    {IR(58432, 8), 461}, // MINIMUM in tosa_001000_1
    {IR(58440, 4), 462}, // MUL in tosa_001000_1
    {IR(58513, 7), 475}, // NEGATE in tosa_001000_1
    {IR(58653, 4), 490}, // PAD in tosa_001000_1
    {IR(58444, 4), 463}, // POW in tosa_001000_1
    {IR(58520, 11), 476}, // RECIPROCAL in tosa_001000_1
    {IR(58576, 11), 483}, // REDUCE_ALL in tosa_001000_1
    {IR(58587, 11), 484}, // REDUCE_ANY in tosa_001000_1
    {IR(58598, 11), 485}, // REDUCE_MAX in tosa_001000_1
    {IR(58609, 11), 486}, // REDUCE_MIN in tosa_001000_1
    {IR(58620, 15), 487}, // REDUCE_PRODUCT in tosa_001000_1
    {IR(58635, 11), 488}, // REDUCE_SUM in tosa_001000_1
    {IR(58721, 8), 500}, // RESCALE in tosa_001000_1
    {IR(58657, 8), 491}, // RESHAPE in tosa_001000_1
    {IR(58709, 7), 498}, // RESIZE in tosa_001000_1
    {IR(58665, 8), 492}, // REVERSE in tosa_001000_1
    {IR(58234, 7), 443}, // RFFT2D in tosa_001000_1
    {IR(58531, 6), 477}, // RSQRT in tosa_001000_1
    {IR(58701, 8), 497}, // SCATTER in tosa_001000_1
    {IR(58541, 7), 479}, // SELECT in tosa_001000_1
    {IR(58268, 8), 447}, // SIGMOID in tosa_001000_1
    {IR(58537, 4), 478}, // SIN in tosa_001000_1
    {IR(58673, 6), 493}, // SLICE in tosa_001000_1
    {IR(58448, 4), 464}, // SUB in tosa_001000_1
    {IR(58452, 6), 465}, // TABLE in tosa_001000_1
    {IR(58276, 5), 448}, // TANH in tosa_001000_1
    {IR(58679, 5), 494}, // TILE in tosa_001000_1
    {IR(58684, 10), 495}, // TRANSPOSE in tosa_001000_1
    {IR(58241, 17), 444}, // TRANSPOSE_CONV2D in tosa_001000_1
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
  "SPV_EXT_demote_to_helper_invocation\0" // IR(1265, 36)
  "SPV_EXT_descriptor_heap\0" // IR(1301, 24)
  "SPV_EXT_descriptor_indexing\0" // IR(1325, 28)
  "SPV_EXT_float8\0" // IR(1353, 15)
  "SPV_EXT_fragment_fully_covered\0" // IR(1368, 31)
  "SPV_EXT_fragment_invocation_density\0" // IR(1399, 36)
  "SPV_EXT_fragment_shader_interlock\0" // IR(1435, 34)
  "SPV_EXT_long_vector\0" // IR(1469, 20)
  "SPV_EXT_mesh_shader\0" // IR(1489, 20)
  "SPV_EXT_ocp_microscaling_types\0" // IR(1509, 31)
  "SPV_EXT_opacity_micromap\0" // IR(1540, 25)
  "SPV_EXT_optnone\0" // IR(1565, 16)
  "SPV_EXT_physical_storage_buffer\0" // IR(1581, 32)
  "SPV_EXT_relaxed_printf_string_address_space\0" // IR(1613, 44)
  "SPV_EXT_replicated_composites\0" // IR(1657, 30)
  "SPV_EXT_shader_64bit_indexing\0" // IR(1687, 30)
  "SPV_EXT_shader_atomic_float16_add\0" // IR(1717, 34)
  "SPV_EXT_shader_atomic_float_add\0" // IR(1751, 32)
  "SPV_EXT_shader_atomic_float_min_max\0" // IR(1783, 36)
  "SPV_EXT_shader_image_int64\0" // IR(1819, 27)
  "SPV_EXT_shader_invocation_reorder\0" // IR(1846, 34)
  "SPV_EXT_shader_stencil_export\0" // IR(1880, 30)
  "SPV_EXT_shader_subgroup_partitioned\0" // IR(1910, 36)
  "SPV_EXT_shader_tile_image\0" // IR(1946, 26)
  "SPV_EXT_shader_viewport_index_layer\0" // IR(1972, 36)
  "SPV_EXT_split_barrier\0" // IR(2008, 22)
  "SPV_GOOGLE_decorate_string\0" // IR(2030, 27)
  "SPV_GOOGLE_hlsl_functionality1\0" // IR(2057, 31)
  "SPV_GOOGLE_user_type\0" // IR(2088, 21)
  "SPV_INTEL_16bit_atomics\0" // IR(2109, 24)
  "SPV_INTEL_2d_block_io\0" // IR(2133, 22)
  "SPV_INTEL_arbitrary_precision_fixed_point\0" // IR(2155, 42)
  "SPV_INTEL_arbitrary_precision_floating_point\0" // IR(2197, 45)
  "SPV_INTEL_arbitrary_precision_integers\0" // IR(2242, 39)
  "SPV_INTEL_bfloat16_conversion\0" // IR(2281, 30)
  "SPV_INTEL_bindless_images\0" // IR(2311, 26)
  "SPV_INTEL_blocking_pipes\0" // IR(2337, 25)
  "SPV_INTEL_cache_controls\0" // IR(2362, 25)
  "SPV_INTEL_debug_module\0" // IR(2387, 23)
  "SPV_INTEL_device_barrier\0" // IR(2410, 25)
  "SPV_INTEL_device_side_avc_motion_estimation\0" // IR(2435, 44)
  "SPV_INTEL_float_controls2\0" // IR(2479, 26)
  "SPV_INTEL_fp_conversions\0" // IR(2505, 25)
  "SPV_INTEL_fp_fast_math_mode\0" // IR(2530, 28)
  "SPV_INTEL_fp_max_error\0" // IR(2558, 23)
  "SPV_INTEL_fpga_argument_interfaces\0" // IR(2581, 35)
  "SPV_INTEL_fpga_buffer_location\0" // IR(2616, 31)
  "SPV_INTEL_fpga_cluster_attributes\0" // IR(2647, 34)
  "SPV_INTEL_fpga_dsp_control\0" // IR(2681, 27)
  "SPV_INTEL_fpga_invocation_pipelining_attributes\0" // IR(2708, 48)
  "SPV_INTEL_fpga_latency_control\0" // IR(2756, 31)
  "SPV_INTEL_fpga_loop_controls\0" // IR(2787, 29)
  "SPV_INTEL_fpga_memory_accesses\0" // IR(2816, 31)
  "SPV_INTEL_fpga_memory_attributes\0" // IR(2847, 33)
  "SPV_INTEL_fpga_reg\0" // IR(2880, 19)
  "SPV_INTEL_function_pointers\0" // IR(2899, 28)
  "SPV_INTEL_function_variants\0" // IR(2927, 28)
  "SPV_INTEL_global_variable_fpga_decorations\0" // IR(2955, 43)
  "SPV_INTEL_global_variable_host_access\0" // IR(2998, 38)
  "SPV_INTEL_inline_assembly\0" // IR(3036, 26)
  "SPV_INTEL_int4\0" // IR(3062, 15)
  "SPV_INTEL_io_pipes\0" // IR(3077, 19)
  "SPV_INTEL_kernel_attributes\0" // IR(3096, 28)
  "SPV_INTEL_long_composites\0" // IR(3124, 26)
  "SPV_INTEL_loop_fuse\0" // IR(3150, 20)
  "SPV_INTEL_masked_gather_scatter\0" // IR(3170, 32)
  "SPV_INTEL_maximum_registers\0" // IR(3202, 28)
  "SPV_INTEL_media_block_io\0" // IR(3230, 25)
  "SPV_INTEL_memory_access_aliasing\0" // IR(3255, 33)
  "SPV_INTEL_optnone\0" // IR(3288, 18)
  "SPV_INTEL_pause\0" // IR(3306, 16)
  "SPV_INTEL_predicated_io\0" // IR(3322, 24)
  "SPV_INTEL_rounded_divide_sqrt\0" // IR(3346, 30)
  "SPV_INTEL_runtime_aligned\0" // IR(3376, 26)
  "SPV_INTEL_shader_integer_functions2\0" // IR(3402, 36)
  "SPV_INTEL_split_barrier\0" // IR(3438, 24)
  "SPV_INTEL_subgroup_bitcast_shuffle\0" // IR(3462, 35)
  "SPV_INTEL_subgroup_buffer_prefetch\0" // IR(3497, 35)
  "SPV_INTEL_subgroup_matrix_multiply_accumulate\0" // IR(3532, 46)
  "SPV_INTEL_subgroups\0" // IR(3578, 20)
  "SPV_INTEL_task_sequence\0" // IR(3598, 24)
  "SPV_INTEL_tensor_float32_conversion\0" // IR(3622, 36)
  "SPV_INTEL_ternary_bitwise_function\0" // IR(3658, 35)
  "SPV_INTEL_unstructured_loop_controls\0" // IR(3693, 37)
  "SPV_INTEL_usm_storage_classes\0" // IR(3730, 30)
  "SPV_INTEL_variable_length_array\0" // IR(3760, 32)
  "SPV_INTEL_vector_compute\0" // IR(3792, 25)
  "SPV_KHR_16bit_storage\0" // IR(3817, 22)
  "SPV_KHR_8bit_storage\0" // IR(3839, 21)
  "SPV_KHR_abort\0" // IR(3860, 14)
  "SPV_KHR_bfloat16\0" // IR(3874, 17)
  "SPV_KHR_bit_instructions\0" // IR(3891, 25)
  "SPV_KHR_compute_shader_derivatives\0" // IR(3916, 35)
  "SPV_KHR_constant_data\0" // IR(3951, 22)
  "SPV_KHR_cooperative_matrix\0" // IR(3973, 27)
  "SPV_KHR_device_group\0" // IR(4000, 21)
  "SPV_KHR_expect_assume\0" // IR(4021, 22)
  "SPV_KHR_float_controls\0" // IR(4043, 23)
  "SPV_KHR_float_controls2\0" // IR(4066, 24)
  "SPV_KHR_fma\0" // IR(4090, 12)
  "SPV_KHR_fragment_shader_barycentric\0" // IR(4102, 36)
  "SPV_KHR_fragment_shading_rate\0" // IR(4138, 30)
  "SPV_KHR_integer_dot_product\0" // IR(4168, 28)
  "SPV_KHR_linkonce_odr\0" // IR(4196, 21)
  "SPV_KHR_maximal_reconvergence\0" // IR(4217, 30)
  "SPV_KHR_multiview\0" // IR(4247, 18)
  "SPV_KHR_no_integer_wrap_decoration\0" // IR(4265, 35)
  "SPV_KHR_non_semantic_info\0" // IR(4300, 26)
  "SPV_KHR_opacity_micromap\0" // IR(4326, 25)
  "SPV_KHR_physical_storage_buffer\0" // IR(4351, 32)
  "SPV_KHR_poison_freeze\0" // IR(4383, 22)
  "SPV_KHR_post_depth_coverage\0" // IR(4405, 28)
  "SPV_KHR_quad_control\0" // IR(4433, 21)
  "SPV_KHR_ray_cull_mask\0" // IR(4454, 22)
  "SPV_KHR_ray_query\0" // IR(4476, 18)
  "SPV_KHR_ray_tracing\0" // IR(4494, 20)
  "SPV_KHR_ray_tracing_position_fetch\0" // IR(4514, 35)
  "SPV_KHR_relaxed_extended_instruction\0" // IR(4549, 37)
  "SPV_KHR_shader_atomic_counter_ops\0" // IR(4586, 34)
  "SPV_KHR_shader_ballot\0" // IR(4620, 22)
  "SPV_KHR_shader_clock\0" // IR(4642, 21)
  "SPV_KHR_shader_draw_parameters\0" // IR(4663, 31)
  "SPV_KHR_storage_buffer_storage_class\0" // IR(4694, 37)
  "SPV_KHR_subgroup_rotate\0" // IR(4731, 24)
  "SPV_KHR_subgroup_uniform_control_flow\0" // IR(4755, 38)
  "SPV_KHR_subgroup_vote\0" // IR(4793, 22)
  "SPV_KHR_terminate_invocation\0" // IR(4815, 29)
  "SPV_KHR_uniform_group_instructions\0" // IR(4844, 35)
  "SPV_KHR_untyped_pointers\0" // IR(4879, 25)
  "SPV_KHR_variable_pointers\0" // IR(4904, 26)
  "SPV_KHR_vulkan_memory_model\0" // IR(4930, 28)
  "SPV_KHR_workgroup_memory_explicit_layout\0" // IR(4958, 41)
  "SPV_NVX_multiview_per_view_attributes\0" // IR(4999, 38)
  "SPV_NV_bindless_texture\0" // IR(5037, 24)
  "SPV_NV_cluster_acceleration_structure\0" // IR(5061, 38)
  "SPV_NV_compute_shader_derivatives\0" // IR(5099, 34)
  "SPV_NV_cooperative_matrix\0" // IR(5133, 26)
  "SPV_NV_cooperative_matrix2\0" // IR(5159, 27)
  "SPV_NV_cooperative_matrix_decode_vector\0" // IR(5186, 40)
  "SPV_NV_cooperative_vector\0" // IR(5226, 26)
  "SPV_NV_displacement_micromap\0" // IR(5252, 29)
  "SPV_NV_fragment_shader_barycentric\0" // IR(5281, 35)
  "SPV_NV_geometry_shader_passthrough\0" // IR(5316, 35)
  "SPV_NV_linear_swept_spheres\0" // IR(5351, 28)
  "SPV_NV_mesh_shader\0" // IR(5379, 19)
  "SPV_NV_push_constant_bank\0" // IR(5398, 26)
  "SPV_NV_raw_access_chains\0" // IR(5424, 25)
  "SPV_NV_ray_tracing\0" // IR(5449, 19)
  "SPV_NV_ray_tracing_motion_blur\0" // IR(5468, 31)
  "SPV_NV_sample_mask_override_coverage\0" // IR(5499, 37)
  "SPV_NV_shader_atomic_fp16_vector\0" // IR(5536, 33)
  "SPV_NV_shader_image_footprint\0" // IR(5569, 30)
  "SPV_NV_shader_invocation_reorder\0" // IR(5599, 33)
  "SPV_NV_shader_sm_builtins\0" // IR(5632, 26)
  "SPV_NV_shader_subgroup_partitioned\0" // IR(5658, 35)
  "SPV_NV_shading_rate\0" // IR(5693, 20)
  "SPV_NV_stereo_view_rendering\0" // IR(5713, 29)
  "SPV_NV_tensor_addressing\0" // IR(5742, 25)
  "SPV_NV_viewport_array2\0" // IR(5767, 23)
  "SPV_QCOM_bfloat16_muladd\0" // IR(5790, 25)
  "SPV_QCOM_cooperative_matrix_conversion\0" // IR(5815, 39)
  "SPV_QCOM_image_processing\0" // IR(5854, 26)
  "SPV_QCOM_image_processing2\0" // IR(5880, 27)
  "SPV_QCOM_image_processing3\0" // IR(5907, 27)
  "SPV_QCOM_multiple_wait_queues\0" // IR(5934, 30)
  "SPV_QCOM_subgroup_size\0" // IR(5964, 23)
  "SPV_QCOM_tile_shading\0" // IR(5987, 22)
  "SPV_SAMSUNG_intrinsic\0" // IR(6009, 22)
  "SPV_VALIDATOR_ignore_type_decl_unique\0" // IR(6031, 38)
  "SPV_VALVE_mixed_float_dot_product\0" // IR(6069, 34)
  "ReadOnly\0" // IR(6103, 9)
  "Kernel\0" // IR(6112, 7)
  "WriteOnly\0" // IR(6119, 10)
  "ReadWrite\0" // IR(6129, 10)
  "Logical\0" // IR(6139, 8)
  "Physical32\0" // IR(6147, 11)
  "Addresses\0" // IR(6158, 10)
  "Physical64\0" // IR(6168, 11)
  "PhysicalStorageBuffer64\0" // IR(6179, 24)
  "PhysicalStorageBuffer64EXT\0" // IR(6203, 27)
  "PhysicalStorageBufferAddresses\0" // IR(6230, 31)
  "Position\0" // IR(6261, 9)
  "Shader\0" // IR(6270, 7)
  "PointSize\0" // IR(6277, 10)
  "ClipDistance\0" // IR(6287, 13)
  "CullDistance\0" // IR(6300, 13)
  "VertexId\0" // IR(6313, 9)
  "InstanceId\0" // IR(6322, 11)
  "PrimitiveId\0" // IR(6333, 12)
  "Geometry\0" // IR(6345, 9)
  "Tessellation\0" // IR(6354, 13)
  "RayTracingNV\0" // IR(6367, 13)
  "RayTracingKHR\0" // IR(6380, 14)
  "MeshShadingNV\0" // IR(6394, 14)
  "MeshShadingEXT\0" // IR(6408, 15)
  "InvocationId\0" // IR(6423, 13)
  "Layer\0" // IR(6436, 6)
  "ShaderLayer\0" // IR(6442, 12)
  "ShaderViewportIndexLayerEXT\0" // IR(6454, 28)
  "ViewportIndex\0" // IR(6482, 14)
  "MultiViewport\0" // IR(6496, 14)
  "ShaderViewportIndex\0" // IR(6510, 20)
  "TessLevelOuter\0" // IR(6530, 15)
  "TessLevelInner\0" // IR(6545, 15)
  "TessCoord\0" // IR(6560, 10)
  "PatchVertices\0" // IR(6570, 14)
  "FragCoord\0" // IR(6584, 10)
  "PointCoord\0" // IR(6594, 11)
  "FrontFacing\0" // IR(6605, 12)
  "SampleId\0" // IR(6617, 9)
  "SampleRateShading\0" // IR(6626, 18)
  "SamplePosition\0" // IR(6644, 15)
  "SampleMask\0" // IR(6659, 11)
  "FragDepth\0" // IR(6670, 10)
  "HelperInvocation\0" // IR(6680, 17)
  "NumWorkgroups\0" // IR(6697, 14)
  "WorkgroupSize\0" // IR(6711, 14)
  "WorkgroupId\0" // IR(6725, 12)
  "LocalInvocationId\0" // IR(6737, 18)
  "GlobalInvocationId\0" // IR(6755, 19)
  "LocalInvocationIndex\0" // IR(6774, 21)
  "WorkDim\0" // IR(6795, 8)
  "GlobalSize\0" // IR(6803, 11)
  "EnqueuedWorkgroupSize\0" // IR(6814, 22)
  "GlobalOffset\0" // IR(6836, 13)
  "GlobalLinearId\0" // IR(6849, 15)
  "SubgroupSize\0" // IR(6864, 13)
  "GroupNonUniform\0" // IR(6877, 16)
  "SubgroupBallotKHR\0" // IR(6893, 18)
  "SubgroupMaxSize\0" // IR(6911, 16)
  "NumSubgroups\0" // IR(6927, 13)
  "NumEnqueuedSubgroups\0" // IR(6940, 21)
  "SubgroupId\0" // IR(6961, 11)
  "SubgroupLocalInvocationId\0" // IR(6972, 26)
  "VertexIndex\0" // IR(6998, 12)
  "InstanceIndex\0" // IR(7010, 14)
  "CoreIDARM\0" // IR(7024, 10)
  "CoreBuiltinsARM\0" // IR(7034, 16)
  "CoreCountARM\0" // IR(7050, 13)
  "CoreMaxIDARM\0" // IR(7063, 13)
  "WarpIDARM\0" // IR(7076, 10)
  "WarpMaxIDARM\0" // IR(7086, 13)
  "SubgroupEqMask\0" // IR(7099, 15)
  "SubgroupEqMaskKHR\0" // IR(7114, 18)
  "GroupNonUniformBallot\0" // IR(7132, 22)
  "SubgroupGeMask\0" // IR(7154, 15)
  "SubgroupGeMaskKHR\0" // IR(7169, 18)
  "SubgroupGtMask\0" // IR(7187, 15)
  "SubgroupGtMaskKHR\0" // IR(7202, 18)
  "SubgroupLeMask\0" // IR(7220, 15)
  "SubgroupLeMaskKHR\0" // IR(7235, 18)
  "SubgroupLtMask\0" // IR(7253, 15)
  "SubgroupLtMaskKHR\0" // IR(7268, 18)
  "BaseVertex\0" // IR(7286, 11)
  "DrawParameters\0" // IR(7297, 15)
  "BaseInstance\0" // IR(7312, 13)
  "DrawIndex\0" // IR(7325, 10)
  "PrimitiveShadingRateKHR\0" // IR(7335, 24)
  "FragmentShadingRateKHR\0" // IR(7359, 23)
  "DeviceIndex\0" // IR(7382, 12)
  "DeviceGroup\0" // IR(7394, 12)
  "ViewIndex\0" // IR(7406, 10)
  "MultiView\0" // IR(7416, 10)
  "ShadingRateKHR\0" // IR(7426, 15)
  "TileOffsetQCOM\0" // IR(7441, 15)
  "TileShadingQCOM\0" // IR(7456, 16)
  "TileDimensionQCOM\0" // IR(7472, 18)
  "TileApronSizeQCOM\0" // IR(7490, 18)
  "BaryCoordNoPerspAMD\0" // IR(7508, 20)
  "BaryCoordNoPerspCentroidAMD\0" // IR(7528, 28)
  "BaryCoordNoPerspSampleAMD\0" // IR(7556, 26)
  "BaryCoordSmoothAMD\0" // IR(7582, 19)
  "BaryCoordSmoothCentroidAMD\0" // IR(7601, 27)
  "BaryCoordSmoothSampleAMD\0" // IR(7628, 25)
  "BaryCoordPullModelAMD\0" // IR(7653, 22)
  "FragStencilRefEXT\0" // IR(7675, 18)
  "StencilExportEXT\0" // IR(7693, 17)
  "RemainingRecursionLevelsAMDX\0" // IR(7710, 29)
  "ShaderEnqueueAMDX\0" // IR(7739, 18)
  "ShaderIndexAMDX\0" // IR(7757, 16)
  "SamplerHeapEXT\0" // IR(7773, 15)
  "DescriptorHeapEXT\0" // IR(7788, 18)
  "ResourceHeapEXT\0" // IR(7806, 16)
  "HitInstanceLevelAMDX\0" // IR(7822, 21)
  "RayTracingMultiLevelAccelerationStructureAMDX\0" // IR(7843, 46)
  "ViewportMaskNV\0" // IR(7889, 15)
  "ShaderViewportMaskNV\0" // IR(7904, 21)
  "SecondaryPositionNV\0" // IR(7925, 20)
  "ShaderStereoViewNV\0" // IR(7945, 19)
  "SecondaryViewportMaskNV\0" // IR(7964, 24)
  "PositionPerViewNV\0" // IR(7988, 18)
  "PerViewAttributesNV\0" // IR(8006, 20)
  "ViewportMaskPerViewNV\0" // IR(8026, 22)
  "FullyCoveredEXT\0" // IR(8048, 16)
  "FragmentFullyCoveredEXT\0" // IR(8064, 24)
  "TaskCountNV\0" // IR(8088, 12)
  "PrimitiveCountNV\0" // IR(8100, 17)
  "PrimitiveIndicesNV\0" // IR(8117, 19)
  "ClipDistancePerViewNV\0" // IR(8136, 22)
  "CullDistancePerViewNV\0" // IR(8158, 22)
  "LayerPerViewNV\0" // IR(8180, 15)
  "MeshViewCountNV\0" // IR(8195, 16)
  "MeshViewIndicesNV\0" // IR(8211, 18)
  "BaryCoordKHR\0" // IR(8229, 13)
  "BaryCoordNV\0" // IR(8242, 12)
  "FragmentBarycentricKHR\0" // IR(8254, 23)
  "BaryCoordNoPerspKHR\0" // IR(8277, 20)
  "BaryCoordNoPerspNV\0" // IR(8297, 19)
  "FragSizeEXT\0" // IR(8316, 12)
  "FragmentSizeNV\0" // IR(8328, 15)
  "FragmentDensityEXT\0" // IR(8343, 19)
  "FragInvocationCountEXT\0" // IR(8362, 23)
  "InvocationsPerPixelNV\0" // IR(8385, 22)
  "PrimitivePointIndicesEXT\0" // IR(8407, 25)
  "PrimitiveLineIndicesEXT\0" // IR(8432, 24)
  "PrimitiveTriangleIndicesEXT\0" // IR(8456, 28)
  "CullPrimitiveEXT\0" // IR(8484, 17)
  "LaunchIdKHR\0" // IR(8501, 12)
  "LaunchIdNV\0" // IR(8513, 11)
  "LaunchSizeKHR\0" // IR(8524, 14)
  "LaunchSizeNV\0" // IR(8538, 13)
  "WorldRayOriginKHR\0" // IR(8551, 18)
  "WorldRayOriginNV\0" // IR(8569, 17)
  "WorldRayDirectionKHR\0" // IR(8586, 21)
  "WorldRayDirectionNV\0" // IR(8607, 20)
  "ObjectRayOriginKHR\0" // IR(8627, 19)
  "ObjectRayOriginNV\0" // IR(8646, 18)
  "ObjectRayDirectionKHR\0" // IR(8664, 22)
  "ObjectRayDirectionNV\0" // IR(8686, 21)
  "RayTminKHR\0" // IR(8707, 11)
  "RayTminNV\0" // IR(8718, 10)
  "RayTmaxKHR\0" // IR(8728, 11)
  "RayTmaxNV\0" // IR(8739, 10)
  "InstanceCustomIndexKHR\0" // IR(8749, 23)
  "InstanceCustomIndexNV\0" // IR(8772, 22)
  "ObjectToWorldKHR\0" // IR(8794, 17)
  "ObjectToWorldNV\0" // IR(8811, 16)
  "WorldToObjectKHR\0" // IR(8827, 17)
  "WorldToObjectNV\0" // IR(8844, 16)
  "HitTNV\0" // IR(8860, 7)
  "HitKindKHR\0" // IR(8867, 11)
  "HitKindNV\0" // IR(8878, 10)
  "CurrentRayTimeNV\0" // IR(8888, 17)
  "RayTracingMotionBlurNV\0" // IR(8905, 23)
  "HitTriangleVertexPositionsKHR\0" // IR(8928, 30)
  "RayTracingPositionFetchKHR\0" // IR(8958, 27)
  "HitMicroTriangleVertexPositionsNV\0" // IR(8985, 34)
  "RayTracingDisplacementMicromapNV\0" // IR(9019, 33)
  "HitMicroTriangleVertexBarycentricsNV\0" // IR(9052, 37)
  "IncomingRayFlagsKHR\0" // IR(9089, 20)
  "IncomingRayFlagsNV\0" // IR(9109, 19)
  "RayGeometryIndexKHR\0" // IR(9128, 20)
  "HitIsSphereNV\0" // IR(9148, 14)
  "RayTracingSpheresGeometryNV\0" // IR(9162, 28)
  "HitIsLSSNV\0" // IR(9190, 11)
  "RayTracingLinearSweptSpheresGeometryNV\0" // IR(9201, 39)
  "HitSpherePositionNV\0" // IR(9240, 20)
  "WarpsPerSMNV\0" // IR(9260, 13)
  "ShaderSMBuiltinsNV\0" // IR(9273, 19)
  "SMCountNV\0" // IR(9292, 10)
  "WarpIDNV\0" // IR(9302, 9)
  "SMIDNV\0" // IR(9311, 7)
  "HitLSSPositionsNV\0" // IR(9318, 18)
  "HitKindFrontFacingMicroTriangleNV\0" // IR(9336, 34)
  "HitKindBackFacingMicroTriangleNV\0" // IR(9370, 33)
  "HitSphereRadiusNV\0" // IR(9403, 18)
  "HitLSSRadiiNV\0" // IR(9421, 14)
  "ClusterIDNV\0" // IR(9435, 12)
  "RayTracingClusterAccelerationStructureNV\0" // IR(9447, 41)
  "CullMaskKHR\0" // IR(9488, 12)
  "RayCullMaskKHR\0" // IR(9500, 15)
  "DeviceBarrierExecutionValidINTEL\0" // IR(9515, 33)
  "DeviceBarrierValidINTEL\0" // IR(9548, 24)
  "DeviceBarrierINTEL\0" // IR(9572, 19)
  "Matrix\0" // IR(9591, 7)
  "Linkage\0" // IR(9598, 8)
  "Vector16\0" // IR(9606, 9)
  "Float16Buffer\0" // IR(9615, 14)
  "Float16\0" // IR(9629, 8)
  "Float64\0" // IR(9637, 8)
  "Int64\0" // IR(9645, 6)
  "Int64Atomics\0" // IR(9651, 13)
  "ImageBasic\0" // IR(9664, 11)
  "ImageReadWrite\0" // IR(9675, 15)
  "ImageMipmap\0" // IR(9690, 12)
  "Pipes\0" // IR(9702, 6)
  "Groups\0" // IR(9708, 7)
  "DeviceEnqueue\0" // IR(9715, 14)
  "LiteralSampler\0" // IR(9729, 15)
  "AtomicStorage\0" // IR(9744, 14)
  "Int16\0" // IR(9758, 6)
  "TessellationPointSize\0" // IR(9764, 22)
  "GeometryPointSize\0" // IR(9786, 18)
  "ImageGatherExtended\0" // IR(9804, 20)
  "StorageImageMultisample\0" // IR(9824, 24)
  "UniformBufferArrayDynamicIndexing\0" // IR(9848, 34)
  "SampledImageArrayDynamicIndexing\0" // IR(9882, 33)
  "StorageBufferArrayDynamicIndexing\0" // IR(9915, 34)
  "StorageImageArrayDynamicIndexing\0" // IR(9949, 33)
  "ImageCubeArray\0" // IR(9982, 15)
  "SampledCubeArray\0" // IR(9997, 17)
  "ImageRect\0" // IR(10014, 10)
  "SampledRect\0" // IR(10024, 12)
  "GenericPointer\0" // IR(10036, 15)
  "Int8\0" // IR(10051, 5)
  "InputAttachment\0" // IR(10056, 16)
  "SparseResidency\0" // IR(10072, 16)
  "MinLod\0" // IR(10088, 7)
  "Sampled1D\0" // IR(10095, 10)
  "Image1D\0" // IR(10105, 8)
  "SampledBuffer\0" // IR(10113, 14)
  "ImageBuffer\0" // IR(10127, 12)
  "ImageMSArray\0" // IR(10139, 13)
  "StorageImageExtendedFormats\0" // IR(10152, 28)
  "ImageQuery\0" // IR(10180, 11)
  "DerivativeControl\0" // IR(10191, 18)
  "InterpolationFunction\0" // IR(10209, 22)
  "TransformFeedback\0" // IR(10231, 18)
  "GeometryStreams\0" // IR(10249, 16)
  "StorageImageReadWithoutFormat\0" // IR(10265, 30)
  "StorageImageWriteWithoutFormat\0" // IR(10295, 31)
  "SubgroupDispatch\0" // IR(10326, 17)
  "NamedBarrier\0" // IR(10343, 13)
  "PipeStorage\0" // IR(10356, 12)
  "GroupNonUniformVote\0" // IR(10368, 20)
  "GroupNonUniformArithmetic\0" // IR(10388, 26)
  "GroupNonUniformShuffle\0" // IR(10414, 23)
  "GroupNonUniformShuffleRelative\0" // IR(10437, 31)
  "GroupNonUniformClustered\0" // IR(10468, 25)
  "GroupNonUniformQuad\0" // IR(10493, 20)
  "UniformDecoration\0" // IR(10513, 18)
  "TileImageColorReadAccessEXT\0" // IR(10531, 28)
  "TileImageDepthReadAccessEXT\0" // IR(10559, 28)
  "TileImageStencilReadAccessEXT\0" // IR(10587, 30)
  "TensorsARM\0" // IR(10617, 11)
  "StorageTensorArrayDynamicIndexingARM\0" // IR(10628, 37)
  "StorageTensorArrayNonUniformIndexingARM\0" // IR(10665, 40)
  "GraphARM\0" // IR(10705, 9)
  "CooperativeMatrixLayoutsARM\0" // IR(10714, 28)
  "Float8EXT\0" // IR(10742, 10)
  "Float8CooperativeMatrixEXT\0" // IR(10752, 27)
  "CooperativeMatrixKHR\0" // IR(10779, 21)
  "Float6EXT\0" // IR(10800, 10)
  "Float4EXT\0" // IR(10810, 10)
  "Float8UnsignedE8M0EXT\0" // IR(10820, 22)
  "MXInt8EXT\0" // IR(10842, 10)
  "BitcastExtractEXT\0" // IR(10852, 18)
  "WorkgroupMemoryExplicitLayoutKHR\0" // IR(10870, 33)
  "WorkgroupMemoryExplicitLayout8BitAccessKHR\0" // IR(10903, 43)
  "WorkgroupMemoryExplicitLayout16BitAccessKHR\0" // IR(10946, 44)
  "SubgroupVoteKHR\0" // IR(10990, 16)
  "StorageBuffer16BitAccess\0" // IR(11006, 25)
  "StorageUniformBufferBlock16\0" // IR(11031, 28)
  "UniformAndStorageBuffer16BitAccess\0" // IR(11059, 35)
  "StorageUniform16\0" // IR(11094, 17)
  "StoragePushConstant16\0" // IR(11111, 22)
  "StorageInputOutput16\0" // IR(11133, 21)
  "VariablePointersStorageBuffer\0" // IR(11154, 30)
  "VariablePointers\0" // IR(11184, 17)
  "AtomicStorageOps\0" // IR(11201, 17)
  "SampleMaskPostDepthCoverage\0" // IR(11218, 28)
  "StorageBuffer8BitAccess\0" // IR(11246, 24)
  "UniformAndStorageBuffer8BitAccess\0" // IR(11270, 34)
  "StoragePushConstant8\0" // IR(11304, 21)
  "DenormPreserve\0" // IR(11325, 15)
  "DenormFlushToZero\0" // IR(11340, 18)
  "SignedZeroInfNanPreserve\0" // IR(11358, 25)
  "RoundingModeRTE\0" // IR(11383, 16)
  "RoundingModeRTZ\0" // IR(11399, 16)
  "RayQueryProvisionalKHR\0" // IR(11415, 23)
  "RayQueryKHR\0" // IR(11438, 12)
  "UntypedPointersKHR\0" // IR(11450, 19)
  "RayTraversalPrimitiveCullingKHR\0" // IR(11469, 32)
  "TextureSampleWeightedQCOM\0" // IR(11501, 26)
  "TextureBoxFilterQCOM\0" // IR(11527, 21)
  "TextureBlockMatchQCOM\0" // IR(11548, 22)
  "CooperativeMatrixConversionQCOM\0" // IR(11570, 32)
  "TextureBlockMatch2QCOM\0" // IR(11602, 23)
  "BFloat16MulAddQCOM\0" // IR(11625, 19)
  "SubgroupSizeQCOM\0" // IR(11644, 17)
  "MultipleWaitQueuesQCOM\0" // IR(11661, 23)
  "ImageGatherLinearQCOM\0" // IR(11684, 22)
  "ImageGatherExtendedModesQCOM\0" // IR(11706, 29)
  "Float16ImageAMD\0" // IR(11735, 16)
  "ImageGatherBiasLodAMD\0" // IR(11751, 22)
  "FragmentMaskAMD\0" // IR(11773, 16)
  "ImageReadWriteLodAMD\0" // IR(11789, 21)
  "Int64ImageEXT\0" // IR(11810, 14)
  "ShaderClockKHR\0" // IR(11824, 15)
  "QuadControlKHR\0" // IR(11839, 15)
  "Int4TypeINTEL\0" // IR(11854, 14)
  "Int4CooperativeMatrixINTEL\0" // IR(11868, 27)
  "BFloat16TypeKHR\0" // IR(11895, 16)
  "BFloat16DotProductKHR\0" // IR(11911, 22)
  "BFloat16CooperativeMatrixKHR\0" // IR(11933, 29)
  "AbortKHR\0" // IR(11962, 9)
  "ConstantDataKHR\0" // IR(11971, 16)
  "PoisonFreezeKHR\0" // IR(11987, 16)
  "WeakLinkageAMD\0" // IR(12003, 15)
  "RayQueryMultiLevelAccelerationStructureAMDX\0" // IR(12018, 44)
  "SampleMaskOverrideCoverageNV\0" // IR(12062, 29)
  "GeometryShaderPassthroughNV\0" // IR(12091, 28)
  "ShaderViewportIndexLayerNV\0" // IR(12119, 27)
  "ImageFootprintNV\0" // IR(12146, 17)
  "FragmentBarycentricNV\0" // IR(12163, 22)
  "ComputeDerivativeGroupQuadsKHR\0" // IR(12185, 31)
  "ComputeDerivativeGroupQuadsNV\0" // IR(12216, 30)
  "ShadingRateNV\0" // IR(12246, 14)
  "GroupNonUniformPartitionedEXT\0" // IR(12260, 30)
  "GroupNonUniformPartitionedNV\0" // IR(12290, 29)
  "ShaderNonUniform\0" // IR(12319, 17)
  "ShaderNonUniformEXT\0" // IR(12336, 20)
  "RuntimeDescriptorArray\0" // IR(12356, 23)
  "RuntimeDescriptorArrayEXT\0" // IR(12379, 26)
  "InputAttachmentArrayDynamicIndexing\0" // IR(12405, 36)
  "InputAttachmentArrayDynamicIndexingEXT\0" // IR(12441, 39)
  "UniformTexelBufferArrayDynamicIndexing\0" // IR(12480, 39)
  "UniformTexelBufferArrayDynamicIndexingEXT\0" // IR(12519, 42)
  "StorageTexelBufferArrayDynamicIndexing\0" // IR(12561, 39)
  "StorageTexelBufferArrayDynamicIndexingEXT\0" // IR(12600, 42)
  "UniformBufferArrayNonUniformIndexing\0" // IR(12642, 37)
  "UniformBufferArrayNonUniformIndexingEXT\0" // IR(12679, 40)
  "SampledImageArrayNonUniformIndexing\0" // IR(12719, 36)
  "SampledImageArrayNonUniformIndexingEXT\0" // IR(12755, 39)
  "StorageBufferArrayNonUniformIndexing\0" // IR(12794, 37)
  "StorageBufferArrayNonUniformIndexingEXT\0" // IR(12831, 40)
  "StorageImageArrayNonUniformIndexing\0" // IR(12871, 36)
  "StorageImageArrayNonUniformIndexingEXT\0" // IR(12907, 39)
  "InputAttachmentArrayNonUniformIndexing\0" // IR(12946, 39)
  "InputAttachmentArrayNonUniformIndexingEXT\0" // IR(12985, 42)
  "UniformTexelBufferArrayNonUniformIndexing\0" // IR(13027, 42)
  "UniformTexelBufferArrayNonUniformIndexingEXT\0" // IR(13069, 45)
  "StorageTexelBufferArrayNonUniformIndexing\0" // IR(13114, 42)
  "StorageTexelBufferArrayNonUniformIndexingEXT\0" // IR(13156, 45)
  "VulkanMemoryModel\0" // IR(13201, 18)
  "VulkanMemoryModelKHR\0" // IR(13219, 21)
  "VulkanMemoryModelDeviceScope\0" // IR(13240, 29)
  "VulkanMemoryModelDeviceScopeKHR\0" // IR(13269, 32)
  "PhysicalStorageBufferAddressesEXT\0" // IR(13301, 34)
  "ComputeDerivativeGroupLinearKHR\0" // IR(13335, 32)
  "ComputeDerivativeGroupLinearNV\0" // IR(13367, 31)
  "RayTracingProvisionalKHR\0" // IR(13398, 25)
  "CooperativeMatrixNV\0" // IR(13423, 20)
  "FragmentShaderSampleInterlockEXT\0" // IR(13443, 33)
  "FragmentShaderShadingRateInterlockEXT\0" // IR(13476, 38)
  "FragmentShaderPixelInterlockEXT\0" // IR(13514, 32)
  "DemoteToHelperInvocation\0" // IR(13546, 25)
  "DemoteToHelperInvocationEXT\0" // IR(13571, 28)
  "DisplacementMicromapNV\0" // IR(13599, 23)
  "RayTracingOpacityMicromapKHR\0" // IR(13622, 29)
  "RayTracingOpacityMicromapEXT\0" // IR(13651, 29)
  "ShaderInvocationReorderNV\0" // IR(13680, 26)
  "ShaderInvocationReorderEXT\0" // IR(13706, 27)
  "BindlessTextureNV\0" // IR(13733, 18)
  "RayQueryPositionFetchKHR\0" // IR(13751, 25)
  "CooperativeVectorNV\0" // IR(13776, 20)
  "AtomicFloat16VectorNV\0" // IR(13796, 22)
  "RawAccessChainsNV\0" // IR(13818, 18)
  "PushConstantBanksNV\0" // IR(13836, 20)
  "LongVectorEXT\0" // IR(13856, 14)
  "Shader64BitIndexingEXT\0" // IR(13870, 23)
  "CooperativeMatrixConversionsEXT\0" // IR(13893, 32)
  "CooperativeMatrixReductionsEXT\0" // IR(13925, 31)
  "CooperativeMatrixReductionsNV\0" // IR(13956, 30)
  "CooperativeMatrixConversionsNV\0" // IR(13986, 31)
  "CooperativeMatrixPerElementOperationsEXT\0" // IR(14017, 41)
  "CooperativeMatrixPerElementOperationsNV\0" // IR(14058, 40)
  "CooperativeMatrixTensorAddressingNV\0" // IR(14098, 36)
  "CooperativeMatrixBlockLoadsNV\0" // IR(14134, 30)
  "CooperativeVectorTrainingNV\0" // IR(14164, 28)
  "CooperativeMatrixGetCoordinateEXT\0" // IR(14192, 34)
  "TensorAddressingNV\0" // IR(14226, 19)
  "CooperativeMatrixDecodeVectorNV\0" // IR(14245, 32)
  "SubgroupShuffleINTEL\0" // IR(14277, 21)
  "SubgroupBufferBlockIOINTEL\0" // IR(14298, 27)
  "SubgroupImageBlockIOINTEL\0" // IR(14325, 26)
  "SubgroupImageMediaBlockIOINTEL\0" // IR(14351, 31)
  "RoundToInfinityINTEL\0" // IR(14382, 21)
  "FloatingPointModeINTEL\0" // IR(14403, 23)
  "IntegerFunctions2INTEL\0" // IR(14426, 23)
  "FunctionPointersINTEL\0" // IR(14449, 22)
  "IndirectReferencesINTEL\0" // IR(14471, 24)
  "AsmINTEL\0" // IR(14495, 9)
  "AtomicFloat32MinMaxEXT\0" // IR(14504, 23)
  "AtomicFloat64MinMaxEXT\0" // IR(14527, 23)
  "AtomicFloat16MinMaxEXT\0" // IR(14550, 23)
  "VectorComputeINTEL\0" // IR(14573, 19)
  "VectorAnyINTEL\0" // IR(14592, 15)
  "ExpectAssumeKHR\0" // IR(14607, 16)
  "SubgroupAvcMotionEstimationINTEL\0" // IR(14623, 33)
  "SubgroupAvcMotionEstimationIntraINTEL\0" // IR(14656, 38)
  "SubgroupAvcMotionEstimationChromaINTEL\0" // IR(14694, 39)
  "VariableLengthArrayINTEL\0" // IR(14733, 25)
  "FunctionFloatControlINTEL\0" // IR(14758, 26)
  "FPGAMemoryAttributesALTERA\0" // IR(14784, 27)
  "FPGAMemoryAttributesINTEL\0" // IR(14811, 26)
  "FPFastMathModeINTEL\0" // IR(14837, 20)
  "ArbitraryPrecisionIntegersALTERA\0" // IR(14857, 33)
  "ArbitraryPrecisionIntegersINTEL\0" // IR(14890, 32)
  "ArbitraryPrecisionFloatingPointALTERA\0" // IR(14922, 38)
  "ArbitraryPrecisionFloatingPointINTEL\0" // IR(14960, 37)
  "UnstructuredLoopControlsINTEL\0" // IR(14997, 30)
  "FPGALoopControlsALTERA\0" // IR(15027, 23)
  "FPGALoopControlsINTEL\0" // IR(15050, 22)
  "KernelAttributesINTEL\0" // IR(15072, 22)
  "FPGAKernelAttributesINTEL\0" // IR(15094, 26)
  "FPGAMemoryAccessesALTERA\0" // IR(15120, 25)
  "FPGAMemoryAccessesINTEL\0" // IR(15145, 24)
  "FPGAClusterAttributesALTERA\0" // IR(15169, 28)
  "FPGAClusterAttributesINTEL\0" // IR(15197, 27)
  "LoopFuseALTERA\0" // IR(15224, 15)
  "LoopFuseINTEL\0" // IR(15239, 14)
  "FPGADSPControlALTERA\0" // IR(15253, 21)
  "FPGADSPControlINTEL\0" // IR(15274, 20)
  "MemoryAccessAliasingINTEL\0" // IR(15294, 26)
  "FPGAInvocationPipeliningAttributesALTERA\0" // IR(15320, 41)
  "FPGAInvocationPipeliningAttributesINTEL\0" // IR(15361, 40)
  "FPGABufferLocationALTERA\0" // IR(15401, 25)
  "FPGABufferLocationINTEL\0" // IR(15426, 24)
  "ArbitraryPrecisionFixedPointALTERA\0" // IR(15450, 35)
  "ArbitraryPrecisionFixedPointINTEL\0" // IR(15485, 34)
  "USMStorageClassesALTERA\0" // IR(15519, 24)
  "USMStorageClassesINTEL\0" // IR(15543, 23)
  "RuntimeAlignedAttributeALTERA\0" // IR(15566, 30)
  "RuntimeAlignedAttributeINTEL\0" // IR(15596, 29)
  "IOPipesALTERA\0" // IR(15625, 14)
  "IOPipesINTEL\0" // IR(15639, 13)
  "BlockingPipesALTERA\0" // IR(15652, 20)
  "BlockingPipesINTEL\0" // IR(15672, 19)
  "FPGARegALTERA\0" // IR(15691, 14)
  "FPGARegINTEL\0" // IR(15705, 13)
  "DotProductInputAll\0" // IR(15718, 19)
  "DotProductInputAllKHR\0" // IR(15737, 22)
  "DotProductInput4x8Bit\0" // IR(15759, 22)
  "DotProductInput4x8BitKHR\0" // IR(15781, 25)
  "DotProductInput4x8BitPacked\0" // IR(15806, 28)
  "DotProductInput4x8BitPackedKHR\0" // IR(15834, 31)
  "DotProduct\0" // IR(15865, 11)
  "DotProductKHR\0" // IR(15876, 14)
  "ReplicatedCompositesEXT\0" // IR(15890, 24)
  "BitInstructions\0" // IR(15914, 16)
  "GroupNonUniformRotateKHR\0" // IR(15930, 25)
  "FloatControls2\0" // IR(15955, 15)
  "FMAKHR\0" // IR(15970, 7)
  "RayTracingOpacityMicromapExecutionModeKHR\0" // IR(15977, 42)
  "AtomicFloat32AddEXT\0" // IR(16019, 20)
  "AtomicFloat64AddEXT\0" // IR(16039, 20)
  "LongCompositesINTEL\0" // IR(16059, 20)
  "OptNoneEXT\0" // IR(16079, 11)
  "OptNoneINTEL\0" // IR(16090, 13)
  "AtomicFloat16AddEXT\0" // IR(16103, 20)
  "DebugInfoModuleINTEL\0" // IR(16123, 21)
  "BFloat16ConversionINTEL\0" // IR(16144, 24)
  "SplitBarrierEXT\0" // IR(16168, 16)
  "SplitBarrierINTEL\0" // IR(16184, 18)
  "ArithmeticFenceEXT\0" // IR(16202, 19)
  "FPGAClusterAttributesV2ALTERA\0" // IR(16221, 30)
  "FPGAClusterAttributesV2INTEL\0" // IR(16251, 29)
  "FPGAKernelAttributesv2INTEL\0" // IR(16280, 28)
  "TaskSequenceALTERA\0" // IR(16308, 19)
  "TaskSequenceINTEL\0" // IR(16327, 18)
  "FPMaxErrorINTEL\0" // IR(16345, 16)
  "FPGALatencyControlALTERA\0" // IR(16361, 25)
  "FPGALatencyControlINTEL\0" // IR(16386, 24)
  "FPGAArgumentInterfacesALTERA\0" // IR(16410, 29)
  "FPGAArgumentInterfacesINTEL\0" // IR(16439, 28)
  "GlobalVariableHostAccessINTEL\0" // IR(16467, 30)
  "GlobalVariableFPGADecorationsALTERA\0" // IR(16497, 36)
  "GlobalVariableFPGADecorationsINTEL\0" // IR(16533, 35)
  "SubgroupBitcastShuffleINTEL\0" // IR(16568, 28)
  "FloatConversionsFToFINTEL\0" // IR(16596, 26)
  "FloatConversionsFToSINTEL\0" // IR(16622, 26)
  "SubgroupBufferPrefetchINTEL\0" // IR(16648, 28)
  "BFloat16ArithmeticEXT\0" // IR(16676, 22)
  "Subgroup2DBlockIOINTEL\0" // IR(16698, 23)
  "Subgroup2DBlockTransformINTEL\0" // IR(16721, 30)
  "Subgroup2DBlockTransposeINTEL\0" // IR(16751, 30)
  "SubgroupMatrixMultiplyAccumulateINTEL\0" // IR(16781, 38)
  "TernaryBitwiseFunctionINTEL\0" // IR(16819, 28)
  "UntypedVariableLengthArrayINTEL\0" // IR(16847, 32)
  "SpecConditionalINTEL\0" // IR(16879, 21)
  "FunctionVariantsINTEL\0" // IR(16900, 22)
  "AtomicBFloat16AddINTEL\0" // IR(16922, 23)
  "AtomicBFloat16MinMaxINTEL\0" // IR(16945, 26)
  "PredicatedIOINTEL\0" // IR(16971, 18)
  "AtomicInt16CompareExchangeINTEL\0" // IR(16989, 32)
  "Int16AtomicsINTEL\0" // IR(17021, 18)
  "AtomicBFloat16LoadStoreINTEL\0" // IR(17039, 29)
  "RoundedDivideSqrtINTEL\0" // IR(17068, 23)
  "PauseINTEL\0" // IR(17091, 11)
  "GroupUniformArithmeticKHR\0" // IR(17102, 26)
  "TensorFloat32RoundingINTEL\0" // IR(17128, 27)
  "MaskedGatherScatterINTEL\0" // IR(17155, 25)
  "CacheControlsINTEL\0" // IR(17180, 19)
  "RegisterLimitsINTEL\0" // IR(17199, 20)
  "BindlessImagesINTEL\0" // IR(17219, 20)
  "DotProductFloat16AccFloat32VALVE\0" // IR(17239, 33)
  "DotProductFloat16AccFloat16VALVE\0" // IR(17272, 33)
  "DotProductBFloat16AccVALVE\0" // IR(17305, 27)
  "DotProductFloat8AccFloat32VALVE\0" // IR(17332, 32)
  "IntrinsicSAMSUNG\0" // IR(17364, 17)
  "Unspecified\0" // IR(17381, 12)
  "Address\0" // IR(17393, 8)
  "Boolean\0" // IR(17401, 8)
  "Float\0" // IR(17409, 6)
  "Signed\0" // IR(17415, 7)
  "SignedChar\0" // IR(17422, 11)
  "Unsigned\0" // IR(17433, 9)
  "UnsignedChar\0" // IR(17442, 13)
  "Class\0" // IR(17455, 6)
  "Structure\0" // IR(17461, 10)
  "Union\0" // IR(17471, 6)
  "ImportedModule\0" // IR(17477, 15)
  "ImportedDeclaration\0" // IR(17492, 20)
  "None\0" // IR(17512, 5)
  "FlagIsProtected\0" // IR(17517, 16)
  "FlagIsPrivate\0" // IR(17533, 14)
  "FlagIsPublic\0" // IR(17547, 13)
  "FlagIsLocal\0" // IR(17560, 12)
  "FlagIsDefinition\0" // IR(17572, 17)
  "FlagFwdDecl\0" // IR(17589, 12)
  "FlagArtificial\0" // IR(17601, 15)
  "FlagExplicit\0" // IR(17616, 13)
  "FlagPrototyped\0" // IR(17629, 15)
  "FlagObjectPointer\0" // IR(17644, 18)
  "FlagStaticMember\0" // IR(17662, 17)
  "FlagIndirectVariable\0" // IR(17679, 21)
  "FlagLValueReference\0" // IR(17700, 20)
  "FlagRValueReference\0" // IR(17720, 20)
  "FlagIsOptimized\0" // IR(17740, 16)
  "FlagIsEnumClass\0" // IR(17756, 16)
  "FlagTypePassByValue\0" // IR(17772, 20)
  "FlagTypePassByReference\0" // IR(17792, 24)
  "Deref\0" // IR(17816, 6)
  "Plus\0" // IR(17822, 5)
  "Minus\0" // IR(17827, 6)
  "SPV_OPERAND_TYPE_LITERAL_INTEGER\0" // IR(17833, 33)
  "PlusUconst\0" // IR(17866, 11)
  "BitPiece\0" // IR(17877, 9)
  "Swap\0" // IR(17886, 5)
  "Xderef\0" // IR(17891, 7)
  "StackValue\0" // IR(17898, 11)
  "Constu\0" // IR(17909, 7)
  "Fragment\0" // IR(17916, 9)
  "ConstType\0" // IR(17925, 10)
  "VolatileType\0" // IR(17935, 13)
  "RestrictType\0" // IR(17948, 13)
  "AtomicType\0" // IR(17961, 11)
  "Float16NV\0" // IR(17972, 10)
  "Float32NV\0" // IR(17982, 10)
  "Float64NV\0" // IR(17992, 10)
  "SignedInt8NV\0" // IR(18002, 13)
  "SignedInt16NV\0" // IR(18015, 14)
  "SignedInt32NV\0" // IR(18029, 14)
  "SignedInt64NV\0" // IR(18043, 14)
  "UnsignedInt8NV\0" // IR(18057, 15)
  "UnsignedInt16NV\0" // IR(18072, 16)
  "UnsignedInt32NV\0" // IR(18088, 16)
  "UnsignedInt64NV\0" // IR(18104, 16)
  "SignedInt8PackedNV\0" // IR(18120, 19)
  "UnsignedInt8PackedNV\0" // IR(18139, 21)
  "FloatE4M3NV\0" // IR(18160, 12)
  "FloatE5M2NV\0" // IR(18172, 12)
  "RowMajorKHR\0" // IR(18184, 12)
  "ColumnMajorKHR\0" // IR(18196, 15)
  "RowBlockedInterleavedARM\0" // IR(18211, 25)
  "ColumnBlockedInterleavedARM\0" // IR(18236, 28)
  "NoneKHR\0" // IR(18264, 8)
  "MatrixASignedComponentsKHR\0" // IR(18272, 27)
  "MatrixBSignedComponentsKHR\0" // IR(18299, 27)
  "MatrixCSignedComponentsKHR\0" // IR(18326, 27)
  "MatrixResultSignedComponentsKHR\0" // IR(18353, 32)
  "SaturatingAccumulationKHR\0" // IR(18385, 26)
  "Row\0" // IR(18411, 4)
  "Column\0" // IR(18415, 7)
  "2x2\0" // IR(18422, 4)
  "MatrixAKHR\0" // IR(18426, 11)
  "MatrixBKHR\0" // IR(18437, 11)
  "MatrixAccumulatorKHR\0" // IR(18448, 21)
  "RowMajorNV\0" // IR(18469, 11)
  "ColumnMajorNV\0" // IR(18480, 14)
  "InferencingOptimalNV\0" // IR(18494, 21)
  "TrainingOptimalNV\0" // IR(18515, 18)
  "RelaxedPrecision\0" // IR(18533, 17)
  "SpecId\0" // IR(18550, 7)
  "Block\0" // IR(18557, 6)
  "BufferBlock\0" // IR(18563, 12)
  "RowMajor\0" // IR(18575, 9)
  "ColMajor\0" // IR(18584, 9)
  "ArrayStride\0" // IR(18593, 12)
  "MatrixStride\0" // IR(18605, 13)
  "GLSLShared\0" // IR(18618, 11)
  "GLSLPacked\0" // IR(18629, 11)
  "CPacked\0" // IR(18640, 8)
  "SPV_OPERAND_TYPE_BUILT_IN\0" // IR(18648, 26)
  "BuiltIn\0" // IR(18674, 8)
  "NoPerspective\0" // IR(18682, 14)
  "Flat\0" // IR(18696, 5)
  "Patch\0" // IR(18701, 6)
  "Centroid\0" // IR(18707, 9)
  "Sample\0" // IR(18716, 7)
  "Invariant\0" // IR(18723, 10)
  "Restrict\0" // IR(18733, 9)
  "Aliased\0" // IR(18742, 8)
  "Volatile\0" // IR(18750, 9)
  "Constant\0" // IR(18759, 9)
  "Coherent\0" // IR(18768, 9)
  "NonWritable\0" // IR(18777, 12)
  "NonReadable\0" // IR(18789, 12)
  "Uniform\0" // IR(18801, 8)
  "SPV_OPERAND_TYPE_SCOPE_ID\0" // IR(18809, 26)
  "UniformId\0" // IR(18835, 10)
  "SaturatedConversion\0" // IR(18845, 20)
  "Stream\0" // IR(18865, 7)
  "Location\0" // IR(18872, 9)
  "Component\0" // IR(18881, 10)
  "Index\0" // IR(18891, 6)
  "Binding\0" // IR(18897, 8)
  "DescriptorSet\0" // IR(18905, 14)
  "Offset\0" // IR(18919, 7)
  "XfbBuffer\0" // IR(18926, 10)
  "XfbStride\0" // IR(18936, 10)
  "SPV_OPERAND_TYPE_FUNCTION_PARAMETER_ATTRIBUTE\0" // IR(18946, 46)
  "FuncParamAttr\0" // IR(18992, 14)
  "SPV_OPERAND_TYPE_FP_ROUNDING_MODE\0" // IR(19006, 34)
  "FPRoundingMode\0" // IR(19040, 15)
  "SPV_OPERAND_TYPE_FP_FAST_MATH_MODE\0" // IR(19055, 35)
  "FPFastMathMode\0" // IR(19090, 15)
  "SPV_OPERAND_TYPE_LITERAL_STRING\0" // IR(19105, 32)
  "SPV_OPERAND_TYPE_LINKAGE_TYPE\0" // IR(19137, 30)
  "LinkageAttributes\0" // IR(19167, 18)
  "NoContraction\0" // IR(19185, 14)
  "InputAttachmentIndex\0" // IR(19199, 21)
  "Alignment\0" // IR(19220, 10)
  "MaxByteOffset\0" // IR(19230, 14)
  "SPV_OPERAND_TYPE_ID\0" // IR(19244, 20)
  "AlignmentId\0" // IR(19264, 12)
  "MaxByteOffsetId\0" // IR(19276, 16)
  "SaturatedToLargestFloat8NormalConversionEXT\0" // IR(19292, 44)
  "NoSignedWrap\0" // IR(19336, 13)
  "NoUnsignedWrap\0" // IR(19349, 15)
  "WeightTextureQCOM\0" // IR(19364, 18)
  "BlockMatchTextureQCOM\0" // IR(19382, 22)
  "BlockMatchSamplerQCOM\0" // IR(19404, 22)
  "ExplicitInterpAMD\0" // IR(19426, 18)
  "NodeSharesPayloadLimitsWithAMDX\0" // IR(19444, 32)
  "NodeMaxPayloadsAMDX\0" // IR(19476, 20)
  "TrackFinishWritingAMDX\0" // IR(19496, 23)
  "PayloadNodeNameAMDX\0" // IR(19519, 20)
  "PayloadNodeBaseIndexAMDX\0" // IR(19539, 25)
  "PayloadNodeSparseArrayAMDX\0" // IR(19564, 27)
  "PayloadNodeArraySizeAMDX\0" // IR(19591, 25)
  "PayloadDispatchIndirectAMDX\0" // IR(19616, 28)
  "ArrayStrideIdEXT\0" // IR(19644, 17)
  "OffsetIdEXT\0" // IR(19661, 12)
  "UTFEncodedKHR\0" // IR(19673, 14)
  "OverrideCoverageNV\0" // IR(19687, 19)
  "PassthroughNV\0" // IR(19706, 14)
  "ViewportRelativeNV\0" // IR(19720, 19)
  "SecondaryViewportRelativeNV\0" // IR(19739, 28)
  "PerPrimitiveEXT\0" // IR(19767, 16)
  "PerPrimitiveNV\0" // IR(19783, 15)
  "PerViewNV\0" // IR(19798, 10)
  "PerTaskNV\0" // IR(19808, 10)
  "PerVertexKHR\0" // IR(19818, 13)
  "PerVertexNV\0" // IR(19831, 12)
  "NonUniform\0" // IR(19843, 11)
  "NonUniformEXT\0" // IR(19854, 14)
  "RestrictPointer\0" // IR(19868, 16)
  "RestrictPointerEXT\0" // IR(19884, 19)
  "AliasedPointer\0" // IR(19903, 15)
  "AliasedPointerEXT\0" // IR(19918, 18)
  "MemberOffsetNV\0" // IR(19936, 15)
  "HitObjectShaderRecordBufferNV\0" // IR(19951, 30)
  "HitObjectShaderRecordBufferEXT\0" // IR(19981, 31)
  "BankNV\0" // IR(20012, 7)
  "BindlessSamplerNV\0" // IR(20019, 18)
  "BindlessImageNV\0" // IR(20037, 16)
  "BoundSamplerNV\0" // IR(20053, 15)
  "BoundImageNV\0" // IR(20068, 13)
  "CooperativeMatrixTransposeEXT\0" // IR(20081, 30)
  "SIMTCallINTEL\0" // IR(20111, 14)
  "ReferencedIndirectlyINTEL\0" // IR(20125, 26)
  "ClobberINTEL\0" // IR(20151, 13)
  "SideEffectsINTEL\0" // IR(20164, 17)
  "VectorComputeVariableINTEL\0" // IR(20181, 27)
  "FuncParamIOKindINTEL\0" // IR(20208, 21)
  "VectorComputeFunctionINTEL\0" // IR(20229, 27)
  "StackCallINTEL\0" // IR(20256, 15)
  "GlobalVariableOffsetINTEL\0" // IR(20271, 26)
  "CounterBuffer\0" // IR(20297, 14)
  "HlslCounterBufferGOOGLE\0" // IR(20311, 24)
  "UserSemantic\0" // IR(20335, 13)
  "HlslSemanticGOOGLE\0" // IR(20348, 19)
  "UserTypeGOOGLE\0" // IR(20367, 15)
  "FunctionRoundingModeINTEL\0" // IR(20382, 26)
  "SPV_OPERAND_TYPE_FPDENORM_MODE\0" // IR(20408, 31)
  "FunctionDenormModeINTEL\0" // IR(20439, 24)
  "RegisterALTERA\0" // IR(20463, 15)
  "RegisterINTEL\0" // IR(20478, 14)
  "MemoryALTERA\0" // IR(20492, 13)
  "MemoryINTEL\0" // IR(20505, 12)
  "NumbanksALTERA\0" // IR(20517, 15)
  "NumbanksINTEL\0" // IR(20532, 14)
  "BankwidthALTERA\0" // IR(20546, 16)
  "BankwidthINTEL\0" // IR(20562, 15)
  "MaxPrivateCopiesALTERA\0" // IR(20577, 23)
  "MaxPrivateCopiesINTEL\0" // IR(20600, 22)
  "SinglepumpALTERA\0" // IR(20622, 17)
  "SinglepumpINTEL\0" // IR(20639, 16)
  "DoublepumpALTERA\0" // IR(20655, 17)
  "DoublepumpINTEL\0" // IR(20672, 16)
  "MaxReplicatesALTERA\0" // IR(20688, 20)
  "MaxReplicatesINTEL\0" // IR(20708, 19)
  "SimpleDualPortALTERA\0" // IR(20727, 21)
  "SimpleDualPortINTEL\0" // IR(20748, 20)
  "MergeALTERA\0" // IR(20768, 12)
  "MergeINTEL\0" // IR(20780, 11)
  "SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER\0" // IR(20791, 42)
  "BankBitsALTERA\0" // IR(20833, 15)
  "BankBitsINTEL\0" // IR(20848, 14)
  "ForcePow2DepthALTERA\0" // IR(20862, 21)
  "ForcePow2DepthINTEL\0" // IR(20883, 20)
  "StridesizeALTERA\0" // IR(20903, 17)
  "StridesizeINTEL\0" // IR(20920, 16)
  "WordsizeALTERA\0" // IR(20936, 15)
  "WordsizeINTEL\0" // IR(20951, 14)
  "TrueDualPortALTERA\0" // IR(20965, 19)
  "TrueDualPortINTEL\0" // IR(20984, 18)
  "BurstCoalesceALTERA\0" // IR(21002, 20)
  "BurstCoalesceINTEL\0" // IR(21022, 19)
  "CacheSizeALTERA\0" // IR(21041, 16)
  "CacheSizeINTEL\0" // IR(21057, 15)
  "DontStaticallyCoalesceALTERA\0" // IR(21072, 29)
  "DontStaticallyCoalesceINTEL\0" // IR(21101, 28)
  "PrefetchALTERA\0" // IR(21129, 15)
  "PrefetchINTEL\0" // IR(21144, 14)
  "StallEnableALTERA\0" // IR(21158, 18)
  "StallEnableINTEL\0" // IR(21176, 17)
  "FuseLoopsInFunctionALTERA\0" // IR(21193, 26)
  "FuseLoopsInFunctionINTEL\0" // IR(21219, 25)
  "MathOpDSPModeALTERA\0" // IR(21244, 20)
  "MathOpDSPModeINTEL\0" // IR(21264, 19)
  "AliasScopeINTEL\0" // IR(21283, 16)
  "NoAliasINTEL\0" // IR(21299, 13)
  "InitiationIntervalALTERA\0" // IR(21312, 25)
  "InitiationIntervalINTEL\0" // IR(21337, 24)
  "MaxConcurrencyALTERA\0" // IR(21361, 21)
  "MaxConcurrencyINTEL\0" // IR(21382, 20)
  "PipelineEnableALTERA\0" // IR(21402, 21)
  "PipelineEnableINTEL\0" // IR(21423, 20)
  "BufferLocationALTERA\0" // IR(21443, 21)
  "BufferLocationINTEL\0" // IR(21464, 20)
  "IOPipeStorageALTERA\0" // IR(21484, 20)
  "IOPipeStorageINTEL\0" // IR(21504, 19)
  "SPV_OPERAND_TYPE_FPOPERATION_MODE\0" // IR(21523, 34)
  "FunctionFloatingPointModeINTEL\0" // IR(21557, 31)
  "SingleElementVectorINTEL\0" // IR(21588, 25)
  "VectorComputeCallableFunctionINTEL\0" // IR(21613, 35)
  "MediaBlockIOINTEL\0" // IR(21648, 18)
  "StallFreeALTERA\0" // IR(21666, 16)
  "StallFreeINTEL\0" // IR(21682, 15)
  "SPV_OPERAND_TYPE_LITERAL_FLOAT\0" // IR(21697, 31)
  "FPMaxErrorDecorationINTEL\0" // IR(21728, 26)
  "LatencyControlLabelALTERA\0" // IR(21754, 26)
  "LatencyControlLabelINTEL\0" // IR(21780, 25)
  "LatencyControlConstraintALTERA\0" // IR(21805, 31)
  "LatencyControlConstraintINTEL\0" // IR(21836, 30)
  "ConduitKernelArgumentALTERA\0" // IR(21866, 28)
  "ConduitKernelArgumentINTEL\0" // IR(21894, 27)
  "RegisterMapKernelArgumentALTERA\0" // IR(21921, 32)
  "RegisterMapKernelArgumentINTEL\0" // IR(21953, 31)
  "MMHostInterfaceAddressWidthALTERA\0" // IR(21984, 34)
  "MMHostInterfaceAddressWidthINTEL\0" // IR(22018, 33)
  "MMHostInterfaceDataWidthALTERA\0" // IR(22051, 31)
  "MMHostInterfaceDataWidthINTEL\0" // IR(22082, 30)
  "MMHostInterfaceLatencyALTERA\0" // IR(22112, 29)
  "MMHostInterfaceLatencyINTEL\0" // IR(22141, 28)
  "SPV_OPERAND_TYPE_ACCESS_QUALIFIER\0" // IR(22169, 34)
  "MMHostInterfaceReadWriteModeALTERA\0" // IR(22203, 35)
  "MMHostInterfaceReadWriteModeINTEL\0" // IR(22238, 34)
  "MMHostInterfaceMaxBurstALTERA\0" // IR(22272, 30)
  "MMHostInterfaceMaxBurstINTEL\0" // IR(22302, 29)
  "MMHostInterfaceWaitRequestALTERA\0" // IR(22331, 33)
  "MMHostInterfaceWaitRequestINTEL\0" // IR(22364, 32)
  "StableKernelArgumentALTERA\0" // IR(22396, 27)
  "StableKernelArgumentINTEL\0" // IR(22423, 26)
  "SPV_OPERAND_TYPE_HOST_ACCESS_QUALIFIER\0" // IR(22449, 39)
  "HostAccessINTEL\0" // IR(22488, 16)
  "SPV_OPERAND_TYPE_INITIALIZATION_MODE_QUALIFIER\0" // IR(22504, 47)
  "InitModeALTERA\0" // IR(22551, 15)
  "InitModeINTEL\0" // IR(22566, 14)
  "ImplementInRegisterMapALTERA\0" // IR(22580, 29)
  "ImplementInRegisterMapINTEL\0" // IR(22609, 28)
  "ConditionalINTEL\0" // IR(22637, 17)
  "SPV_OPERAND_TYPE_LOAD_CACHE_CONTROL\0" // IR(22654, 36)
  "CacheControlLoadINTEL\0" // IR(22690, 22)
  "SPV_OPERAND_TYPE_STORE_CACHE_CONTROL\0" // IR(22712, 37)
  "CacheControlStoreINTEL\0" // IR(22749, 23)
  "1D\0" // IR(22772, 3)
  "2D\0" // IR(22775, 3)
  "3D\0" // IR(22778, 3)
  "Cube\0" // IR(22781, 5)
  "Rect\0" // IR(22786, 5)
  "Buffer\0" // IR(22791, 7)
  "SubpassData\0" // IR(22798, 12)
  "TileImageDataEXT\0" // IR(22810, 17)
  "Invocations\0" // IR(22827, 12)
  "SpacingEqual\0" // IR(22839, 13)
  "SpacingFractionalEven\0" // IR(22852, 22)
  "SpacingFractionalOdd\0" // IR(22874, 21)
  "VertexOrderCw\0" // IR(22895, 14)
  "VertexOrderCcw\0" // IR(22909, 15)
  "PixelCenterInteger\0" // IR(22924, 19)
  "OriginUpperLeft\0" // IR(22943, 16)
  "OriginLowerLeft\0" // IR(22959, 16)
  "EarlyFragmentTests\0" // IR(22975, 19)
  "PointMode\0" // IR(22994, 10)
  "Xfb\0" // IR(23004, 4)
  "DepthReplacing\0" // IR(23008, 15)
  "DepthGreater\0" // IR(23023, 13)
  "DepthLess\0" // IR(23036, 10)
  "DepthUnchanged\0" // IR(23046, 15)
  "LocalSize\0" // IR(23061, 10)
  "LocalSizeHint\0" // IR(23071, 14)
  "InputPoints\0" // IR(23085, 12)
  "InputLines\0" // IR(23097, 11)
  "InputLinesAdjacency\0" // IR(23108, 20)
  "Triangles\0" // IR(23128, 10)
  "InputTrianglesAdjacency\0" // IR(23138, 24)
  "Quads\0" // IR(23162, 6)
  "Isolines\0" // IR(23168, 9)
  "OutputVertices\0" // IR(23177, 15)
  "OutputPoints\0" // IR(23192, 13)
  "OutputLineStrip\0" // IR(23205, 16)
  "OutputTriangleStrip\0" // IR(23221, 20)
  "VecTypeHint\0" // IR(23241, 12)
  "ContractionOff\0" // IR(23253, 15)
  "Initializer\0" // IR(23268, 12)
  "Finalizer\0" // IR(23280, 10)
  "SubgroupsPerWorkgroup\0" // IR(23290, 22)
  "SubgroupsPerWorkgroupId\0" // IR(23312, 24)
  "LocalSizeId\0" // IR(23336, 12)
  "LocalSizeHintId\0" // IR(23348, 16)
  "NonCoherentColorAttachmentReadEXT\0" // IR(23364, 34)
  "NonCoherentDepthAttachmentReadEXT\0" // IR(23398, 34)
  "NonCoherentStencilAttachmentReadEXT\0" // IR(23432, 36)
  "SubgroupUniformControlFlowKHR\0" // IR(23468, 30)
  "PostDepthCoverage\0" // IR(23498, 18)
  "NonCoherentTileAttachmentReadQCOM\0" // IR(23516, 34)
  "TileShadingRateQCOM\0" // IR(23550, 20)
  "SubgroupSizeHalfQCOM\0" // IR(23570, 21)
  "SubgroupSizeFullQCOM\0" // IR(23591, 21)
  "EarlyAndLateFragmentTestsAMD\0" // IR(23612, 29)
  "StencilRefReplacingEXT\0" // IR(23641, 23)
  "CoalescingAMDX\0" // IR(23664, 15)
  "IsApiEntryAMDX\0" // IR(23679, 15)
  "MaxNodeRecursionAMDX\0" // IR(23694, 21)
  "StaticNumWorkgroupsAMDX\0" // IR(23715, 24)
  "MaxNumWorkgroupsAMDX\0" // IR(23739, 21)
  "StencilRefUnchangedFrontAMD\0" // IR(23760, 28)
  "StencilRefGreaterFrontAMD\0" // IR(23788, 26)
  "StencilRefLessFrontAMD\0" // IR(23814, 23)
  "StencilRefUnchangedBackAMD\0" // IR(23837, 27)
  "StencilRefGreaterBackAMD\0" // IR(23864, 25)
  "StencilRefLessBackAMD\0" // IR(23889, 22)
  "QuadDerivativesKHR\0" // IR(23911, 19)
  "RequireFullQuadsKHR\0" // IR(23930, 20)
  "SharesInputWithAMDX\0" // IR(23950, 20)
  "ArithmeticPoisonKHR\0" // IR(23970, 20)
  "OutputLinesEXT\0" // IR(23990, 15)
  "OutputLinesNV\0" // IR(24005, 14)
  "OutputPrimitivesEXT\0" // IR(24019, 20)
  "OutputPrimitivesNV\0" // IR(24039, 19)
  "DerivativeGroupQuadsKHR\0" // IR(24058, 24)
  "DerivativeGroupQuadsNV\0" // IR(24082, 23)
  "DerivativeGroupLinearKHR\0" // IR(24105, 25)
  "DerivativeGroupLinearNV\0" // IR(24130, 24)
  "OutputTrianglesEXT\0" // IR(24154, 19)
  "OutputTrianglesNV\0" // IR(24173, 18)
  "PixelInterlockOrderedEXT\0" // IR(24191, 25)
  "PixelInterlockUnorderedEXT\0" // IR(24216, 27)
  "SampleInterlockOrderedEXT\0" // IR(24243, 26)
  "SampleInterlockUnorderedEXT\0" // IR(24269, 28)
  "ShadingRateInterlockOrderedEXT\0" // IR(24297, 31)
  "ShadingRateInterlockUnorderedEXT\0" // IR(24328, 33)
  "SharedLocalMemorySizeINTEL\0" // IR(24361, 27)
  "RoundingModeRTPINTEL\0" // IR(24388, 21)
  "RoundingModeRTNINTEL\0" // IR(24409, 21)
  "FloatingPointModeALTINTEL\0" // IR(24430, 26)
  "FloatingPointModeIEEEINTEL\0" // IR(24456, 27)
  "MaxWorkgroupSizeINTEL\0" // IR(24483, 22)
  "MaxWorkDimINTEL\0" // IR(24505, 16)
  "NoGlobalOffsetINTEL\0" // IR(24521, 20)
  "NumSIMDWorkitemsINTEL\0" // IR(24541, 22)
  "SchedulerTargetFmaxMhzINTEL\0" // IR(24563, 28)
  "MaximallyReconvergesKHR\0" // IR(24591, 24)
  "FPFastMathDefault\0" // IR(24615, 18)
  "OpacityMicromapIdKHR\0" // IR(24633, 21)
  "StreamingInterfaceINTEL\0" // IR(24654, 24)
  "RegisterMapInterfaceINTEL\0" // IR(24678, 26)
  "NamedBarrierCountINTEL\0" // IR(24704, 23)
  "MaximumRegistersINTEL\0" // IR(24727, 22)
  "MaximumRegistersIdINTEL\0" // IR(24749, 24)
  "SPV_OPERAND_TYPE_NAMED_MAXIMUM_NUMBER_OF_REGISTERS\0" // IR(24773, 51)
  "NamedMaximumRegistersINTEL\0" // IR(24824, 27)
  "Vertex\0" // IR(24851, 7)
  "TessellationControl\0" // IR(24858, 20)
  "TessellationEvaluation\0" // IR(24878, 23)
  "GLCompute\0" // IR(24901, 10)
  "TaskNV\0" // IR(24911, 7)
  "MeshNV\0" // IR(24918, 7)
  "RayGenerationKHR\0" // IR(24925, 17)
  "RayGenerationNV\0" // IR(24942, 16)
  "IntersectionKHR\0" // IR(24958, 16)
  "IntersectionNV\0" // IR(24974, 15)
  "AnyHitKHR\0" // IR(24989, 10)
  "AnyHitNV\0" // IR(24999, 9)
  "ClosestHitKHR\0" // IR(25008, 14)
  "ClosestHitNV\0" // IR(25022, 13)
  "MissKHR\0" // IR(25035, 8)
  "MissNV\0" // IR(25043, 7)
  "CallableKHR\0" // IR(25050, 12)
  "CallableNV\0" // IR(25062, 11)
  "TaskEXT\0" // IR(25073, 8)
  "MeshEXT\0" // IR(25081, 8)
  "Preserve\0" // IR(25089, 9)
  "FlushToZero\0" // IR(25098, 12)
  "BFloat16KHR\0" // IR(25110, 12)
  "Float8E4M3EXT\0" // IR(25122, 14)
  "Float8E5M2EXT\0" // IR(25136, 14)
  "Float6E2M3EXT\0" // IR(25150, 14)
  "Float6E3M2EXT\0" // IR(25164, 14)
  "Float4E2M1EXT\0" // IR(25178, 14)
  "IEEE\0" // IR(25192, 5)
  "ALT\0" // IR(25197, 4)
  "NotNaN\0" // IR(25201, 7)
  "NotInf\0" // IR(25208, 7)
  "NSZ\0" // IR(25215, 4)
  "AllowRecip\0" // IR(25219, 11)
  "Fast\0" // IR(25230, 5)
  "AllowContract\0" // IR(25235, 14)
  "AllowContractFastINTEL\0" // IR(25249, 23)
  "AllowReassoc\0" // IR(25272, 13)
  "AllowReassocINTEL\0" // IR(25285, 18)
  "AllowTransform\0" // IR(25303, 15)
  "RTE\0" // IR(25318, 4)
  "RTZ\0" // IR(25322, 4)
  "RTP\0" // IR(25326, 4)
  "RTN\0" // IR(25330, 4)
  "Vertical2Pixels\0" // IR(25334, 16)
  "Vertical4Pixels\0" // IR(25350, 16)
  "Horizontal2Pixels\0" // IR(25366, 18)
  "Horizontal4Pixels\0" // IR(25384, 18)
  "Inline\0" // IR(25402, 7)
  "DontInline\0" // IR(25409, 11)
  "Pure\0" // IR(25420, 5)
  "Const\0" // IR(25425, 6)
  "Zext\0" // IR(25431, 5)
  "Sext\0" // IR(25436, 5)
  "ByVal\0" // IR(25441, 6)
  "Sret\0" // IR(25447, 5)
  "NoAlias\0" // IR(25452, 8)
  "NoCapture\0" // IR(25460, 10)
  "NoWrite\0" // IR(25470, 8)
  "NoReadWrite\0" // IR(25478, 12)
  "RuntimeAlignedALTERA\0" // IR(25490, 21)
  "RuntimeAlignedINTEL\0" // IR(25511, 20)
  "Gather4x1QCOM\0" // IR(25531, 14)
  "GatherDQCOM\0" // IR(25545, 12)
  "GatherH2QCOM\0" // IR(25557, 13)
  "GatherV2QCOM\0" // IR(25570, 13)
  "Reduce\0" // IR(25583, 7)
  "InclusiveScan\0" // IR(25590, 14)
  "ExclusiveScan\0" // IR(25604, 14)
  "ClusteredReduce\0" // IR(25618, 16)
  "PartitionedReduceEXT\0" // IR(25634, 21)
  "PartitionedReduceNV\0" // IR(25655, 20)
  "PartitionedInclusiveScanEXT\0" // IR(25675, 28)
  "PartitionedInclusiveScanNV\0" // IR(25703, 27)
  "PartitionedExclusiveScanEXT\0" // IR(25730, 28)
  "PartitionedExclusiveScanNV\0" // IR(25758, 27)
  "NoneINTEL\0" // IR(25785, 10)
  "ReadINTEL\0" // IR(25795, 10)
  "WriteINTEL\0" // IR(25805, 11)
  "ReadWriteINTEL\0" // IR(25816, 15)
  "Bias\0" // IR(25831, 5)
  "Lod\0" // IR(25836, 4)
  "Grad\0" // IR(25840, 5)
  "ConstOffset\0" // IR(25845, 12)
  "ConstOffsets\0" // IR(25857, 13)
  "MakeTexelAvailable\0" // IR(25870, 19)
  "MakeTexelAvailableKHR\0" // IR(25889, 22)
  "MakeTexelVisible\0" // IR(25911, 17)
  "MakeTexelVisibleKHR\0" // IR(25928, 20)
  "NonPrivateTexel\0" // IR(25948, 16)
  "NonPrivateTexelKHR\0" // IR(25964, 19)
  "VolatileTexel\0" // IR(25983, 14)
  "VolatileTexelKHR\0" // IR(25997, 17)
  "SignExtend\0" // IR(26014, 11)
  "ZeroExtend\0" // IR(26025, 11)
  "Nontemporal\0" // IR(26036, 12)
  "Offsets\0" // IR(26048, 8)
  "SnormInt8\0" // IR(26056, 10)
  "SnormInt16\0" // IR(26066, 11)
  "UnormInt8\0" // IR(26077, 10)
  "UnormInt16\0" // IR(26087, 11)
  "UnormShort565\0" // IR(26098, 14)
  "UnormShort555\0" // IR(26112, 14)
  "UnormInt101010\0" // IR(26126, 15)
  "SignedInt8\0" // IR(26141, 11)
  "SignedInt16\0" // IR(26152, 12)
  "SignedInt32\0" // IR(26164, 12)
  "UnsignedInt8\0" // IR(26176, 13)
  "UnsignedInt16\0" // IR(26189, 14)
  "UnsignedInt32\0" // IR(26203, 14)
  "HalfFloat\0" // IR(26217, 10)
  "UnormInt24\0" // IR(26227, 11)
  "UnormInt101010_2\0" // IR(26238, 17)
  "UnormInt10X6EXT\0" // IR(26255, 16)
  "UnsignedIntRaw10EXT\0" // IR(26271, 20)
  "UnsignedIntRaw12EXT\0" // IR(26291, 20)
  "UnormInt2_101010EXT\0" // IR(26311, 20)
  "UnsignedInt10X6EXT\0" // IR(26331, 19)
  "UnsignedInt12X4EXT\0" // IR(26350, 19)
  "UnsignedInt14X2EXT\0" // IR(26369, 19)
  "UnormInt12X4EXT\0" // IR(26388, 16)
  "UnormInt14X2EXT\0" // IR(26404, 16)
  "R\0" // IR(26420, 2)
  "A\0" // IR(26422, 2)
  "RG\0" // IR(26424, 3)
  "RA\0" // IR(26427, 3)
  "RGB\0" // IR(26430, 4)
  "RGBA\0" // IR(26434, 5)
  "BGRA\0" // IR(26439, 5)
  "ARGB\0" // IR(26444, 5)
  "Intensity\0" // IR(26449, 10)
  "Luminance\0" // IR(26459, 10)
  "Rx\0" // IR(26469, 3)
  "RGx\0" // IR(26472, 4)
  "RGBx\0" // IR(26476, 5)
  "Depth\0" // IR(26481, 6)
  "DepthStencil\0" // IR(26487, 13)
  "sRGB\0" // IR(26500, 5)
  "sRGBx\0" // IR(26505, 6)
  "sRGBA\0" // IR(26511, 6)
  "sBGRA\0" // IR(26517, 6)
  "ABGR\0" // IR(26523, 5)
  "InitOnDeviceReprogramALTERA\0" // IR(26528, 28)
  "InitOnDeviceReprogramINTEL\0" // IR(26556, 27)
  "InitOnDeviceResetALTERA\0" // IR(26583, 24)
  "InitOnDeviceResetINTEL\0" // IR(26607, 23)
  "NoWait\0" // IR(26630, 7)
  "WaitKernel\0" // IR(26637, 11)
  "WaitWorkGroup\0" // IR(26648, 14)
  "CmdExecTime\0" // IR(26662, 12)
  "MayUsePrintf\0" // IR(26674, 13)
  "Export\0" // IR(26687, 7)
  "Import\0" // IR(26694, 7)
  "LinkOnceODR\0" // IR(26701, 12)
  "WeakAMD\0" // IR(26713, 8)
  "UncachedINTEL\0" // IR(26721, 14)
  "CachedINTEL\0" // IR(26735, 12)
  "StreamingINTEL\0" // IR(26747, 15)
  "InvalidateAfterReadINTEL\0" // IR(26762, 25)
  "ConstCachedINTEL\0" // IR(26787, 17)
  "Unroll\0" // IR(26804, 7)
  "DontUnroll\0" // IR(26811, 11)
  "DependencyInfinite\0" // IR(26822, 19)
  "DependencyLength\0" // IR(26841, 17)
  "MinIterations\0" // IR(26858, 14)
  "MaxIterations\0" // IR(26872, 14)
  "IterationMultiple\0" // IR(26886, 18)
  "PeelCount\0" // IR(26904, 10)
  "PartialCount\0" // IR(26914, 13)
  "DependencyArrayALTERA\0" // IR(26927, 22)
  "DependencyArrayINTEL\0" // IR(26949, 21)
  "LoopCoalesceALTERA\0" // IR(26970, 19)
  "LoopCoalesceINTEL\0" // IR(26989, 18)
  "MaxInterleavingALTERA\0" // IR(27007, 22)
  "MaxInterleavingINTEL\0" // IR(27029, 21)
  "SpeculatedIterationsALTERA\0" // IR(27050, 27)
  "SpeculatedIterationsINTEL\0" // IR(27077, 26)
  "NoFusionALTERA\0" // IR(27103, 15)
  "NoFusionINTEL\0" // IR(27118, 14)
  "LoopCountALTERA\0" // IR(27132, 16)
  "LoopCountINTEL\0" // IR(27148, 15)
  "MaxReinvocationDelayALTERA\0" // IR(27163, 27)
  "MaxReinvocationDelayINTEL\0" // IR(27190, 26)
  "MatrixASignedComponentsINTEL\0" // IR(27216, 29)
  "MatrixBSignedComponentsINTEL\0" // IR(27245, 29)
  "MatrixCBFloat16INTEL\0" // IR(27274, 21)
  "MatrixResultBFloat16INTEL\0" // IR(27295, 26)
  "MatrixAPackedInt8INTEL\0" // IR(27321, 23)
  "MatrixBPackedInt8INTEL\0" // IR(27344, 23)
  "MatrixAPackedInt4INTEL\0" // IR(27367, 23)
  "MatrixBPackedInt4INTEL\0" // IR(27390, 23)
  "MatrixATF32INTEL\0" // IR(27413, 17)
  "MatrixBTF32INTEL\0" // IR(27430, 17)
  "MatrixAPackedFloat16INTEL\0" // IR(27447, 26)
  "MatrixBPackedFloat16INTEL\0" // IR(27473, 26)
  "MatrixAPackedBFloat16INTEL\0" // IR(27499, 27)
  "MatrixBPackedBFloat16INTEL\0" // IR(27526, 27)
  "Aligned\0" // IR(27553, 8)
  "MakePointerAvailable\0" // IR(27561, 21)
  "MakePointerAvailableKHR\0" // IR(27582, 24)
  "MakePointerVisible\0" // IR(27606, 19)
  "MakePointerVisibleKHR\0" // IR(27625, 22)
  "NonPrivatePointer\0" // IR(27647, 18)
  "NonPrivatePointerKHR\0" // IR(27665, 21)
  "AliasScopeINTELMask\0" // IR(27686, 20)
  "NoAliasINTELMask\0" // IR(27706, 17)
  "Simple\0" // IR(27723, 7)
  "GLSL450\0" // IR(27730, 8)
  "OpenCL\0" // IR(27738, 7)
  "Vulkan\0" // IR(27745, 7)
  "VulkanKHR\0" // IR(27752, 10)
  "Relaxed\0" // IR(27762, 8)
  "Acquire\0" // IR(27770, 8)
  "Release\0" // IR(27778, 8)
  "AcquireRelease\0" // IR(27786, 15)
  "SequentiallyConsistent\0" // IR(27801, 23)
  "UniformMemory\0" // IR(27824, 14)
  "SubgroupMemory\0" // IR(27838, 15)
  "WorkgroupMemory\0" // IR(27853, 16)
  "CrossWorkgroupMemory\0" // IR(27869, 21)
  "AtomicCounterMemory\0" // IR(27890, 20)
  "ImageMemory\0" // IR(27910, 12)
  "OutputMemory\0" // IR(27922, 13)
  "OutputMemoryKHR\0" // IR(27935, 16)
  "MakeAvailable\0" // IR(27951, 14)
  "MakeAvailableKHR\0" // IR(27965, 17)
  "MakeVisible\0" // IR(27982, 12)
  "MakeVisibleKHR\0" // IR(27994, 15)
  "AutoINTEL\0" // IR(28009, 10)
  "WRAP\0" // IR(28019, 5)
  "SAT\0" // IR(28024, 4)
  "SAT_ZERO\0" // IR(28028, 9)
  "SAT_SYM\0" // IR(28037, 8)
  "PackedVectorFormat4x8Bit\0" // IR(28045, 25)
  "PackedVectorFormat4x8BitKHR\0" // IR(28070, 28)
  "TRN\0" // IR(28098, 4)
  "TRN_ZERO\0" // IR(28102, 9)
  "RND\0" // IR(28111, 4)
  "RND_ZERO\0" // IR(28115, 9)
  "RND_INF\0" // IR(28124, 8)
  "RND_MIN_INF\0" // IR(28132, 12)
  "RND_CONV\0" // IR(28144, 9)
  "RND_CONV_ODD\0" // IR(28153, 13)
  "RobustnessPerComponentNV\0" // IR(28166, 25)
  "RobustnessPerElementNV\0" // IR(28191, 23)
  "OpaqueKHR\0" // IR(28214, 10)
  "NoOpaqueKHR\0" // IR(28224, 12)
  "TerminateOnFirstHitKHR\0" // IR(28236, 23)
  "SkipClosestHitShaderKHR\0" // IR(28259, 24)
  "CullBackFacingTrianglesKHR\0" // IR(28283, 27)
  "CullFrontFacingTrianglesKHR\0" // IR(28310, 28)
  "CullOpaqueKHR\0" // IR(28338, 14)
  "CullNoOpaqueKHR\0" // IR(28352, 16)
  "SkipTrianglesKHR\0" // IR(28368, 17)
  "SkipBuiltinPrimitivesNV\0" // IR(28385, 24)
  "SkipAABBsKHR\0" // IR(28409, 13)
  "ForceOpacityMicromap2StateKHR\0" // IR(28422, 30)
  "ForceOpacityMicromap2StateEXT\0" // IR(28452, 30)
  "RayQueryCandidateIntersectionTriangleKHR\0" // IR(28482, 41)
  "RayQueryCandidateIntersectionAABBKHR\0" // IR(28523, 37)
  "RayQueryCommittedIntersectionNoneKHR\0" // IR(28560, 37)
  "RayQueryCommittedIntersectionTriangleKHR\0" // IR(28597, 41)
  "RayQueryCommittedIntersectionGeneratedKHR\0" // IR(28638, 42)
  "RayQueryCandidateIntersectionKHR\0" // IR(28680, 33)
  "RayQueryCommittedIntersectionKHR\0" // IR(28713, 33)
  "ClampToEdge\0" // IR(28746, 12)
  "Clamp\0" // IR(28758, 6)
  "Repeat\0" // IR(28764, 7)
  "RepeatMirrored\0" // IR(28771, 15)
  "Nearest\0" // IR(28786, 8)
  "Linear\0" // IR(28794, 7)
  "Unknown\0" // IR(28801, 8)
  "Rgba32f\0" // IR(28809, 8)
  "Rgba16f\0" // IR(28817, 8)
  "R32f\0" // IR(28825, 5)
  "Rgba8\0" // IR(28830, 6)
  "Rgba8Snorm\0" // IR(28836, 11)
  "Rg32f\0" // IR(28847, 6)
  "Rg16f\0" // IR(28853, 6)
  "R11fG11fB10f\0" // IR(28859, 13)
  "R16f\0" // IR(28872, 5)
  "Rgba16\0" // IR(28877, 7)
  "Rgb10A2\0" // IR(28884, 8)
  "Rg16\0" // IR(28892, 5)
  "Rg8\0" // IR(28897, 4)
  "R16\0" // IR(28901, 4)
  "R8\0" // IR(28905, 3)
  "Rgba16Snorm\0" // IR(28908, 12)
  "Rg16Snorm\0" // IR(28920, 10)
  "Rg8Snorm\0" // IR(28930, 9)
  "R16Snorm\0" // IR(28939, 9)
  "R8Snorm\0" // IR(28948, 8)
  "Rgba32i\0" // IR(28956, 8)
  "Rgba16i\0" // IR(28964, 8)
  "Rgba8i\0" // IR(28972, 7)
  "R32i\0" // IR(28979, 5)
  "Rg32i\0" // IR(28984, 6)
  "Rg16i\0" // IR(28990, 6)
  "Rg8i\0" // IR(28996, 5)
  "R16i\0" // IR(29001, 5)
  "R8i\0" // IR(29006, 4)
  "Rgba32ui\0" // IR(29010, 9)
  "Rgba16ui\0" // IR(29019, 9)
  "Rgba8ui\0" // IR(29028, 8)
  "R32ui\0" // IR(29036, 6)
  "Rgb10a2ui\0" // IR(29042, 10)
  "Rg32ui\0" // IR(29052, 7)
  "Rg16ui\0" // IR(29059, 7)
  "Rg8ui\0" // IR(29066, 6)
  "R16ui\0" // IR(29072, 6)
  "R8ui\0" // IR(29078, 5)
  "R64ui\0" // IR(29083, 6)
  "R64i\0" // IR(29089, 5)
  "CrossDevice\0" // IR(29094, 12)
  "Device\0" // IR(29106, 7)
  "Workgroup\0" // IR(29113, 10)
  "Subgroup\0" // IR(29123, 9)
  "Invocation\0" // IR(29132, 11)
  "QueueFamily\0" // IR(29143, 12)
  "QueueFamilyKHR\0" // IR(29155, 15)
  "ShaderCallKHR\0" // IR(29170, 14)
  "Flatten\0" // IR(29184, 8)
  "DontFlatten\0" // IR(29192, 12)
  "IdentifierPossibleDuplicates\0" // IR(29204, 29)
  "FlagUnknownPhysicalLayout\0" // IR(29233, 26)
  "ESSL\0" // IR(29259, 5)
  "GLSL\0" // IR(29264, 5)
  "OpenCL_C\0" // IR(29269, 9)
  "OpenCL_CPP\0" // IR(29278, 11)
  "HLSL\0" // IR(29289, 5)
  "CPP_for_OpenCL\0" // IR(29294, 15)
  "SYCL\0" // IR(29309, 5)
  "HERO_C\0" // IR(29314, 7)
  "NZSL\0" // IR(29321, 5)
  "WGSL\0" // IR(29326, 5)
  "Slang\0" // IR(29331, 6)
  "Zig\0" // IR(29337, 4)
  "Rust\0" // IR(29341, 5)
  "Pred\0" // IR(29346, 5)
  "ApilaJai\0" // IR(29351, 9)
  "UniformConstant\0" // IR(29360, 16)
  "Input\0" // IR(29376, 6)
  "Output\0" // IR(29382, 7)
  "CrossWorkgroup\0" // IR(29389, 15)
  "Private\0" // IR(29404, 8)
  "Function\0" // IR(29412, 9)
  "Generic\0" // IR(29421, 8)
  "PushConstant\0" // IR(29429, 13)
  "AtomicCounter\0" // IR(29442, 14)
  "Image\0" // IR(29456, 6)
  "StorageBuffer\0" // IR(29462, 14)
  "TileImageEXT\0" // IR(29476, 13)
  "TileAttachmentQCOM\0" // IR(29489, 19)
  "NodePayloadAMDX\0" // IR(29508, 16)
  "CallableDataKHR\0" // IR(29524, 16)
  "CallableDataNV\0" // IR(29540, 15)
  "IncomingCallableDataKHR\0" // IR(29555, 24)
  "IncomingCallableDataNV\0" // IR(29579, 23)
  "RayPayloadKHR\0" // IR(29602, 14)
  "RayPayloadNV\0" // IR(29616, 13)
  "HitAttributeKHR\0" // IR(29629, 16)
  "HitAttributeNV\0" // IR(29645, 15)
  "IncomingRayPayloadKHR\0" // IR(29660, 22)
  "IncomingRayPayloadNV\0" // IR(29682, 21)
  "ShaderRecordBufferKHR\0" // IR(29703, 22)
  "ShaderRecordBufferNV\0" // IR(29725, 21)
  "PhysicalStorageBuffer\0" // IR(29746, 22)
  "PhysicalStorageBufferEXT\0" // IR(29768, 25)
  "HitObjectAttributeNV\0" // IR(29793, 21)
  "TaskPayloadWorkgroupEXT\0" // IR(29814, 24)
  "HitObjectAttributeEXT\0" // IR(29838, 22)
  "CodeSectionINTEL\0" // IR(29860, 17)
  "DeviceOnlyALTERA\0" // IR(29877, 17)
  "DeviceOnlyINTEL\0" // IR(29894, 16)
  "HostOnlyALTERA\0" // IR(29910, 15)
  "HostOnlyINTEL\0" // IR(29925, 14)
  "WriteThroughINTEL\0" // IR(29939, 18)
  "WriteBackINTEL\0" // IR(29957, 15)
  "TensorView\0" // IR(29972, 11)
  "DecodeFunc\0" // IR(29983, 11)
  "DecodeVectorFunc\0" // IR(29994, 17)
  "Undefined\0" // IR(30011, 10)
  "NoneARM\0" // IR(30021, 8)
  "NontemporalARM\0" // IR(30029, 15)
  "OutOfBoundsValueARM\0" // IR(30044, 20)
  "MakeElementAvailableARM\0" // IR(30064, 24)
  "MakeElementVisibleARM\0" // IR(30088, 22)
  "NonPrivateElementARM\0" // IR(30110, 21)
  "Nop\0" // IR(30131, 4)
  "SPV_OPERAND_TYPE_TYPE_ID\0" // IR(30135, 25)
  "SPV_OPERAND_TYPE_RESULT_ID\0" // IR(30160, 27)
  "Undef\0" // IR(30187, 6)
  "SourceContinued\0" // IR(30193, 16)
  "SPV_OPERAND_TYPE_SOURCE_LANGUAGE\0" // IR(30209, 33)
  "SPV_OPERAND_TYPE_OPTIONAL_ID\0" // IR(30242, 29)
  "SPV_OPERAND_TYPE_OPTIONAL_LITERAL_STRING\0" // IR(30271, 41)
  "Source\0" // IR(30312, 7)
  "SourceExtension\0" // IR(30319, 16)
  "Name\0" // IR(30335, 5)
  "MemberName\0" // IR(30340, 11)
  "String\0" // IR(30351, 7)
  "Line\0" // IR(30358, 5)
  "Extension\0" // IR(30363, 10)
  "ExtInstImport\0" // IR(30373, 14)
  "SPV_OPERAND_TYPE_EXTENSION_INSTRUCTION_NUMBER\0" // IR(30387, 46)
  "ExtInst\0" // IR(30433, 8)
  "SPV_OPERAND_TYPE_ADDRESSING_MODEL\0" // IR(30441, 34)
  "SPV_OPERAND_TYPE_MEMORY_MODEL\0" // IR(30475, 30)
  "MemoryModel\0" // IR(30505, 12)
  "SPV_OPERAND_TYPE_EXECUTION_MODEL\0" // IR(30517, 33)
  "SPV_OPERAND_TYPE_VARIABLE_ID\0" // IR(30550, 29)
  "EntryPoint\0" // IR(30579, 11)
  "SPV_OPERAND_TYPE_EXECUTION_MODE\0" // IR(30590, 32)
  "ExecutionMode\0" // IR(30622, 14)
  "SPV_OPERAND_TYPE_CAPABILITY\0" // IR(30636, 28)
  "Capability\0" // IR(30664, 11)
  "TypeVoid\0" // IR(30675, 9)
  "TypeBool\0" // IR(30684, 9)
  "TypeInt\0" // IR(30693, 8)
  "SPV_OPERAND_TYPE_OPTIONAL_FPENCODING\0" // IR(30701, 37)
  "TypeFloat\0" // IR(30738, 10)
  "TypeVector\0" // IR(30748, 11)
  "TypeMatrix\0" // IR(30759, 11)
  "SPV_OPERAND_TYPE_DIMENSIONALITY\0" // IR(30770, 32)
  "SPV_OPERAND_TYPE_SAMPLER_IMAGE_FORMAT\0" // IR(30802, 38)
  "SPV_OPERAND_TYPE_OPTIONAL_ACCESS_QUALIFIER\0" // IR(30840, 43)
  "TypeImage\0" // IR(30883, 10)
  "TypeSampler\0" // IR(30893, 12)
  "TypeSampledImage\0" // IR(30905, 17)
  "TypeArray\0" // IR(30922, 10)
  "TypeRuntimeArray\0" // IR(30932, 17)
  "TypeStruct\0" // IR(30949, 11)
  "TypeOpaque\0" // IR(30960, 11)
  "SPV_OPERAND_TYPE_STORAGE_CLASS\0" // IR(30971, 31)
  "TypePointer\0" // IR(31002, 12)
  "TypeFunction\0" // IR(31014, 13)
  "TypeEvent\0" // IR(31027, 10)
  "TypeDeviceEvent\0" // IR(31037, 16)
  "TypeReserveId\0" // IR(31053, 14)
  "TypeQueue\0" // IR(31067, 10)
  "TypePipe\0" // IR(31077, 9)
  "TypeForwardPointer\0" // IR(31086, 19)
  "ConstantTrue\0" // IR(31105, 13)
  "ConstantFalse\0" // IR(31118, 14)
  "SPV_OPERAND_TYPE_TYPED_LITERAL_NUMBER\0" // IR(31132, 38)
  "ConstantComposite\0" // IR(31170, 18)
  "SPV_OPERAND_TYPE_SAMPLER_ADDRESSING_MODE\0" // IR(31188, 41)
  "SPV_OPERAND_TYPE_SAMPLER_FILTER_MODE\0" // IR(31229, 37)
  "ConstantSampler\0" // IR(31266, 16)
  "ConstantNull\0" // IR(31282, 13)
  "SpecConstantTrue\0" // IR(31295, 17)
  "SpecConstantFalse\0" // IR(31312, 18)
  "SpecConstant\0" // IR(31330, 13)
  "SpecConstantComposite\0" // IR(31343, 22)
  "SPV_OPERAND_TYPE_SPEC_CONSTANT_OP_NUMBER\0" // IR(31365, 41)
  "SpecConstantOp\0" // IR(31406, 15)
  "SPV_OPERAND_TYPE_FUNCTION_CONTROL\0" // IR(31421, 34)
  "FunctionParameter\0" // IR(31455, 18)
  "FunctionEnd\0" // IR(31473, 12)
  "FunctionCall\0" // IR(31485, 13)
  "Variable\0" // IR(31498, 9)
  "ImageTexelPointer\0" // IR(31507, 18)
  "SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS\0" // IR(31525, 40)
  "Load\0" // IR(31565, 5)
  "Store\0" // IR(31570, 6)
  "CopyMemory\0" // IR(31576, 11)
  "CopyMemorySized\0" // IR(31587, 16)
  "AccessChain\0" // IR(31603, 12)
  "InBoundsAccessChain\0" // IR(31615, 20)
  "PtrAccessChain\0" // IR(31635, 15)
  "ArrayLength\0" // IR(31650, 12)
  "GenericPtrMemSemantics\0" // IR(31662, 23)
  "InBoundsPtrAccessChain\0" // IR(31685, 23)
  "SPV_OPERAND_TYPE_DECORATION\0" // IR(31708, 28)
  "Decorate\0" // IR(31736, 9)
  "MemberDecorate\0" // IR(31745, 15)
  "DecorationGroup\0" // IR(31760, 16)
  "GroupDecorate\0" // IR(31776, 14)
  "SPV_OPERAND_TYPE_VARIABLE_ID_LITERAL_INTEGER\0" // IR(31790, 45)
  "GroupMemberDecorate\0" // IR(31835, 20)
  "VectorExtractDynamic\0" // IR(31855, 21)
  "VectorInsertDynamic\0" // IR(31876, 20)
  "VectorShuffle\0" // IR(31896, 14)
  "CompositeConstruct\0" // IR(31910, 19)
  "CompositeExtract\0" // IR(31929, 17)
  "CompositeInsert\0" // IR(31946, 16)
  "CopyObject\0" // IR(31962, 11)
  "Transpose\0" // IR(31973, 10)
  "SampledImage\0" // IR(31983, 13)
  "SPV_OPERAND_TYPE_OPTIONAL_IMAGE\0" // IR(31996, 32)
  "ImageSampleImplicitLod\0" // IR(32028, 23)
  "SPV_OPERAND_TYPE_IMAGE\0" // IR(32051, 23)
  "ImageSampleExplicitLod\0" // IR(32074, 23)
  "ImageSampleDrefImplicitLod\0" // IR(32097, 27)
  "ImageSampleDrefExplicitLod\0" // IR(32124, 27)
  "ImageSampleProjImplicitLod\0" // IR(32151, 27)
  "ImageSampleProjExplicitLod\0" // IR(32178, 27)
  "ImageSampleProjDrefImplicitLod\0" // IR(32205, 31)
  "ImageSampleProjDrefExplicitLod\0" // IR(32236, 31)
  "ImageFetch\0" // IR(32267, 11)
  "ImageGather\0" // IR(32278, 12)
  "ImageDrefGather\0" // IR(32290, 16)
  "ImageRead\0" // IR(32306, 10)
  "ImageWrite\0" // IR(32316, 11)
  "ImageQueryFormat\0" // IR(32327, 17)
  "ImageQueryOrder\0" // IR(32344, 16)
  "ImageQuerySizeLod\0" // IR(32360, 18)
  "ImageQuerySize\0" // IR(32378, 15)
  "ImageQueryLod\0" // IR(32393, 14)
  "ImageQueryLevels\0" // IR(32407, 17)
  "ImageQuerySamples\0" // IR(32424, 18)
  "ConvertFToU\0" // IR(32442, 12)
  "ConvertFToS\0" // IR(32454, 12)
  "ConvertSToF\0" // IR(32466, 12)
  "ConvertUToF\0" // IR(32478, 12)
  "UConvert\0" // IR(32490, 9)
  "SConvert\0" // IR(32499, 9)
  "FConvert\0" // IR(32508, 9)
  "QuantizeToF16\0" // IR(32517, 14)
  "ConvertPtrToU\0" // IR(32531, 14)
  "SatConvertSToU\0" // IR(32545, 15)
  "SatConvertUToS\0" // IR(32560, 15)
  "ConvertUToPtr\0" // IR(32575, 14)
  "PtrCastToGeneric\0" // IR(32589, 17)
  "GenericCastToPtr\0" // IR(32606, 17)
  "GenericCastToPtrExplicit\0" // IR(32623, 25)
  "Bitcast\0" // IR(32648, 8)
  "SNegate\0" // IR(32656, 8)
  "FNegate\0" // IR(32664, 8)
  "IAdd\0" // IR(32672, 5)
  "FAdd\0" // IR(32677, 5)
  "ISub\0" // IR(32682, 5)
  "FSub\0" // IR(32687, 5)
  "IMul\0" // IR(32692, 5)
  "FMul\0" // IR(32697, 5)
  "UDiv\0" // IR(32702, 5)
  "SDiv\0" // IR(32707, 5)
  "FDiv\0" // IR(32712, 5)
  "UMod\0" // IR(32717, 5)
  "SRem\0" // IR(32722, 5)
  "SMod\0" // IR(32727, 5)
  "FRem\0" // IR(32732, 5)
  "FMod\0" // IR(32737, 5)
  "VectorTimesScalar\0" // IR(32742, 18)
  "MatrixTimesScalar\0" // IR(32760, 18)
  "VectorTimesMatrix\0" // IR(32778, 18)
  "MatrixTimesVector\0" // IR(32796, 18)
  "MatrixTimesMatrix\0" // IR(32814, 18)
  "OuterProduct\0" // IR(32832, 13)
  "Dot\0" // IR(32845, 4)
  "IAddCarry\0" // IR(32849, 10)
  "ISubBorrow\0" // IR(32859, 11)
  "UMulExtended\0" // IR(32870, 13)
  "SMulExtended\0" // IR(32883, 13)
  "Any\0" // IR(32896, 4)
  "All\0" // IR(32900, 4)
  "IsNan\0" // IR(32904, 6)
  "IsInf\0" // IR(32910, 6)
  "IsFinite\0" // IR(32916, 9)
  "IsNormal\0" // IR(32925, 9)
  "SignBitSet\0" // IR(32934, 11)
  "LessOrGreater\0" // IR(32945, 14)
  "Ordered\0" // IR(32959, 8)
  "Unordered\0" // IR(32967, 10)
  "LogicalEqual\0" // IR(32977, 13)
  "LogicalNotEqual\0" // IR(32990, 16)
  "LogicalOr\0" // IR(33006, 10)
  "LogicalAnd\0" // IR(33016, 11)
  "LogicalNot\0" // IR(33027, 11)
  "Select\0" // IR(33038, 7)
  "IEqual\0" // IR(33045, 7)
  "INotEqual\0" // IR(33052, 10)
  "UGreaterThan\0" // IR(33062, 13)
  "SGreaterThan\0" // IR(33075, 13)
  "UGreaterThanEqual\0" // IR(33088, 18)
  "SGreaterThanEqual\0" // IR(33106, 18)
  "ULessThan\0" // IR(33124, 10)
  "SLessThan\0" // IR(33134, 10)
  "ULessThanEqual\0" // IR(33144, 15)
  "SLessThanEqual\0" // IR(33159, 15)
  "FOrdEqual\0" // IR(33174, 10)
  "FUnordEqual\0" // IR(33184, 12)
  "FOrdNotEqual\0" // IR(33196, 13)
  "FUnordNotEqual\0" // IR(33209, 15)
  "FOrdLessThan\0" // IR(33224, 13)
  "FUnordLessThan\0" // IR(33237, 15)
  "FOrdGreaterThan\0" // IR(33252, 16)
  "FUnordGreaterThan\0" // IR(33268, 18)
  "FOrdLessThanEqual\0" // IR(33286, 18)
  "FUnordLessThanEqual\0" // IR(33304, 20)
  "FOrdGreaterThanEqual\0" // IR(33324, 21)
  "FUnordGreaterThanEqual\0" // IR(33345, 23)
  "ShiftRightLogical\0" // IR(33368, 18)
  "ShiftRightArithmetic\0" // IR(33386, 21)
  "ShiftLeftLogical\0" // IR(33407, 17)
  "BitwiseOr\0" // IR(33424, 10)
  "BitwiseXor\0" // IR(33434, 11)
  "BitwiseAnd\0" // IR(33445, 11)
  "Not\0" // IR(33456, 4)
  "BitFieldInsert\0" // IR(33460, 15)
  "BitFieldSExtract\0" // IR(33475, 17)
  "BitFieldUExtract\0" // IR(33492, 17)
  "BitReverse\0" // IR(33509, 11)
  "BitCount\0" // IR(33520, 9)
  "DPdx\0" // IR(33529, 5)
  "DPdy\0" // IR(33534, 5)
  "Fwidth\0" // IR(33539, 7)
  "DPdxFine\0" // IR(33546, 9)
  "DPdyFine\0" // IR(33555, 9)
  "FwidthFine\0" // IR(33564, 11)
  "DPdxCoarse\0" // IR(33575, 11)
  "DPdyCoarse\0" // IR(33586, 11)
  "FwidthCoarse\0" // IR(33597, 13)
  "EmitVertex\0" // IR(33610, 11)
  "EndPrimitive\0" // IR(33621, 13)
  "EmitStreamVertex\0" // IR(33634, 17)
  "EndStreamPrimitive\0" // IR(33651, 19)
  "SPV_OPERAND_TYPE_MEMORY_SEMANTICS_ID\0" // IR(33670, 37)
  "ControlBarrier\0" // IR(33707, 15)
  "MemoryBarrier\0" // IR(33722, 14)
  "AtomicLoad\0" // IR(33736, 11)
  "AtomicStore\0" // IR(33747, 12)
  "AtomicExchange\0" // IR(33759, 15)
  "AtomicCompareExchange\0" // IR(33774, 22)
  "AtomicCompareExchangeWeak\0" // IR(33796, 26)
  "AtomicIIncrement\0" // IR(33822, 17)
  "AtomicIDecrement\0" // IR(33839, 17)
  "AtomicIAdd\0" // IR(33856, 11)
  "AtomicISub\0" // IR(33867, 11)
  "AtomicSMin\0" // IR(33878, 11)
  "AtomicUMin\0" // IR(33889, 11)
  "AtomicSMax\0" // IR(33900, 11)
  "AtomicUMax\0" // IR(33911, 11)
  "AtomicAnd\0" // IR(33922, 10)
  "AtomicOr\0" // IR(33932, 9)
  "AtomicXor\0" // IR(33941, 10)
  "Phi\0" // IR(33951, 4)
  "SPV_OPERAND_TYPE_LOOP_CONTROL\0" // IR(33955, 30)
  "LoopMerge\0" // IR(33985, 10)
  "SPV_OPERAND_TYPE_SELECTION_CONTROL\0" // IR(33995, 35)
  "SelectionMerge\0" // IR(34030, 15)
  "Label\0" // IR(34045, 6)
  "Branch\0" // IR(34051, 7)
  "BranchConditional\0" // IR(34058, 18)
  "SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER_ID\0" // IR(34076, 45)
  "Switch\0" // IR(34121, 7)
  "Kill\0" // IR(34128, 5)
  "Return\0" // IR(34133, 7)
  "ReturnValue\0" // IR(34140, 12)
  "Unreachable\0" // IR(34152, 12)
  "LifetimeStart\0" // IR(34164, 14)
  "LifetimeStop\0" // IR(34178, 13)
  "GroupAsyncCopy\0" // IR(34191, 15)
  "GroupWaitEvents\0" // IR(34206, 16)
  "GroupAll\0" // IR(34222, 9)
  "GroupAny\0" // IR(34231, 9)
  "GroupBroadcast\0" // IR(34240, 15)
  "SPV_OPERAND_TYPE_GROUP_OPERATION\0" // IR(34255, 33)
  "GroupIAdd\0" // IR(34288, 10)
  "GroupFAdd\0" // IR(34298, 10)
  "GroupFMin\0" // IR(34308, 10)
  "GroupUMin\0" // IR(34318, 10)
  "GroupSMin\0" // IR(34328, 10)
  "GroupFMax\0" // IR(34338, 10)
  "GroupUMax\0" // IR(34348, 10)
  "GroupSMax\0" // IR(34358, 10)
  "ReadPipe\0" // IR(34368, 9)
  "WritePipe\0" // IR(34377, 10)
  "ReservedReadPipe\0" // IR(34387, 17)
  "ReservedWritePipe\0" // IR(34404, 18)
  "ReserveReadPipePackets\0" // IR(34422, 23)
  "ReserveWritePipePackets\0" // IR(34445, 24)
  "CommitReadPipe\0" // IR(34469, 15)
  "CommitWritePipe\0" // IR(34484, 16)
  "IsValidReserveId\0" // IR(34500, 17)
  "GetNumPipePackets\0" // IR(34517, 18)
  "GetMaxPipePackets\0" // IR(34535, 18)
  "GroupReserveReadPipePackets\0" // IR(34553, 28)
  "GroupReserveWritePipePackets\0" // IR(34581, 29)
  "GroupCommitReadPipe\0" // IR(34610, 20)
  "GroupCommitWritePipe\0" // IR(34630, 21)
  "EnqueueMarker\0" // IR(34651, 14)
  "EnqueueKernel\0" // IR(34665, 14)
  "GetKernelNDrangeSubGroupCount\0" // IR(34679, 30)
  "GetKernelNDrangeMaxSubGroupSize\0" // IR(34709, 32)
  "GetKernelWorkGroupSize\0" // IR(34741, 23)
  "GetKernelPreferredWorkGroupSizeMultiple\0" // IR(34764, 40)
  "RetainEvent\0" // IR(34804, 12)
  "ReleaseEvent\0" // IR(34816, 13)
  "CreateUserEvent\0" // IR(34829, 16)
  "IsValidEvent\0" // IR(34845, 13)
  "SetUserEventStatus\0" // IR(34858, 19)
  "CaptureEventProfilingInfo\0" // IR(34877, 26)
  "GetDefaultQueue\0" // IR(34903, 16)
  "BuildNDRange\0" // IR(34919, 13)
  "ImageSparseSampleImplicitLod\0" // IR(34932, 29)
  "ImageSparseSampleExplicitLod\0" // IR(34961, 29)
  "ImageSparseSampleDrefImplicitLod\0" // IR(34990, 33)
  "ImageSparseSampleDrefExplicitLod\0" // IR(35023, 33)
  "ImageSparseSampleProjImplicitLod\0" // IR(35056, 33)
  "ImageSparseSampleProjExplicitLod\0" // IR(35089, 33)
  "ImageSparseSampleProjDrefImplicitLod\0" // IR(35122, 37)
  "ImageSparseSampleProjDrefExplicitLod\0" // IR(35159, 37)
  "ImageSparseFetch\0" // IR(35196, 17)
  "ImageSparseGather\0" // IR(35213, 18)
  "ImageSparseDrefGather\0" // IR(35231, 22)
  "ImageSparseTexelsResident\0" // IR(35253, 26)
  "NoLine\0" // IR(35279, 7)
  "AtomicFlagTestAndSet\0" // IR(35286, 21)
  "AtomicFlagClear\0" // IR(35307, 16)
  "ImageSparseRead\0" // IR(35323, 16)
  "SizeOf\0" // IR(35339, 7)
  "TypePipeStorage\0" // IR(35346, 16)
  "ConstantPipeStorage\0" // IR(35362, 20)
  "CreatePipeFromPipeStorage\0" // IR(35382, 26)
  "GetKernelLocalSizeForSubgroupCount\0" // IR(35408, 35)
  "GetKernelMaxNumSubgroups\0" // IR(35443, 25)
  "TypeNamedBarrier\0" // IR(35468, 17)
  "NamedBarrierInitialize\0" // IR(35485, 23)
  "MemoryNamedBarrier\0" // IR(35508, 19)
  "ModuleProcessed\0" // IR(35527, 16)
  "ExecutionModeId\0" // IR(35543, 16)
  "DecorateId\0" // IR(35559, 11)
  "GroupNonUniformElect\0" // IR(35570, 21)
  "GroupNonUniformAll\0" // IR(35591, 19)
  "GroupNonUniformAny\0" // IR(35610, 19)
  "GroupNonUniformAllEqual\0" // IR(35629, 24)
  "GroupNonUniformBroadcast\0" // IR(35653, 25)
  "GroupNonUniformBroadcastFirst\0" // IR(35678, 30)
  "GroupNonUniformInverseBallot\0" // IR(35708, 29)
  "GroupNonUniformBallotBitExtract\0" // IR(35737, 32)
  "GroupNonUniformBallotBitCount\0" // IR(35769, 30)
  "GroupNonUniformBallotFindLSB\0" // IR(35799, 29)
  "GroupNonUniformBallotFindMSB\0" // IR(35828, 29)
  "GroupNonUniformShuffleXor\0" // IR(35857, 26)
  "GroupNonUniformShuffleUp\0" // IR(35883, 25)
  "GroupNonUniformShuffleDown\0" // IR(35908, 27)
  "GroupNonUniformIAdd\0" // IR(35935, 20)
  "GroupNonUniformFAdd\0" // IR(35955, 20)
  "GroupNonUniformIMul\0" // IR(35975, 20)
  "GroupNonUniformFMul\0" // IR(35995, 20)
  "GroupNonUniformSMin\0" // IR(36015, 20)
  "GroupNonUniformUMin\0" // IR(36035, 20)
  "GroupNonUniformFMin\0" // IR(36055, 20)
  "GroupNonUniformSMax\0" // IR(36075, 20)
  "GroupNonUniformUMax\0" // IR(36095, 20)
  "GroupNonUniformFMax\0" // IR(36115, 20)
  "GroupNonUniformBitwiseAnd\0" // IR(36135, 26)
  "GroupNonUniformBitwiseOr\0" // IR(36161, 25)
  "GroupNonUniformBitwiseXor\0" // IR(36186, 26)
  "GroupNonUniformLogicalAnd\0" // IR(36212, 26)
  "GroupNonUniformLogicalOr\0" // IR(36238, 25)
  "GroupNonUniformLogicalXor\0" // IR(36263, 26)
  "GroupNonUniformQuadBroadcast\0" // IR(36289, 29)
  "GroupNonUniformQuadSwap\0" // IR(36318, 24)
  "CopyLogical\0" // IR(36342, 12)
  "PtrEqual\0" // IR(36354, 9)
  "PtrNotEqual\0" // IR(36363, 12)
  "PtrDiff\0" // IR(36375, 8)
  "ColorAttachmentReadEXT\0" // IR(36383, 23)
  "DepthAttachmentReadEXT\0" // IR(36406, 23)
  "StencilAttachmentReadEXT\0" // IR(36429, 25)
  "TypeTensorARM\0" // IR(36454, 14)
  "SPV_OPERAND_TYPE_OPTIONAL_TENSOR_OPERANDS\0" // IR(36468, 42)
  "TensorReadARM\0" // IR(36510, 14)
  "TensorWriteARM\0" // IR(36524, 15)
  "TensorQuerySizeARM\0" // IR(36539, 19)
  "GraphConstantARM\0" // IR(36558, 17)
  "GraphEntryPointARM\0" // IR(36575, 19)
  "GraphInputARM\0" // IR(36594, 14)
  "GraphSetOutputARM\0" // IR(36608, 18)
  "GraphEndARM\0" // IR(36626, 12)
  "TypeGraphARM\0" // IR(36638, 13)
  "TerminateInvocation\0" // IR(36651, 20)
  "TypeUntypedPointerKHR\0" // IR(36671, 22)
  "UntypedVariableKHR\0" // IR(36693, 19)
  "UntypedAccessChainKHR\0" // IR(36712, 22)
  "UntypedInBoundsAccessChainKHR\0" // IR(36734, 30)
  "SubgroupFirstInvocationKHR\0" // IR(36764, 27)
  "UntypedPtrAccessChainKHR\0" // IR(36791, 25)
  "UntypedInBoundsPtrAccessChainKHR\0" // IR(36816, 33)
  "UntypedArrayLengthKHR\0" // IR(36849, 22)
  "UntypedPrefetchKHR\0" // IR(36871, 19)
  "FmaKHR\0" // IR(36890, 7)
  "SubgroupAllKHR\0" // IR(36897, 15)
  "SubgroupAnyKHR\0" // IR(36912, 15)
  "SubgroupAllEqualKHR\0" // IR(36927, 20)
  "SubgroupReadInvocationKHR\0" // IR(36947, 26)
  "ExtInstWithForwardRefsKHR\0" // IR(36973, 26)
  "UntypedGroupAsyncCopyKHR\0" // IR(36999, 25)
  "TraceRayKHR\0" // IR(37024, 12)
  "ExecuteCallableKHR\0" // IR(37036, 19)
  "ConvertUToAccelerationStructureKHR\0" // IR(37055, 35)
  "IgnoreIntersectionKHR\0" // IR(37090, 22)
  "TerminateRayKHR\0" // IR(37112, 16)
  "SPV_OPERAND_TYPE_OPTIONAL_PACKED_VECTOR_FORMAT\0" // IR(37128, 47)
  "SDot\0" // IR(37175, 5)
  "SDotKHR\0" // IR(37180, 8)
  "UDot\0" // IR(37188, 5)
  "UDotKHR\0" // IR(37193, 8)
  "SUDot\0" // IR(37201, 6)
  "SUDotKHR\0" // IR(37207, 9)
  "SDotAccSat\0" // IR(37216, 11)
  "SDotAccSatKHR\0" // IR(37227, 14)
  "UDotAccSat\0" // IR(37241, 11)
  "UDotAccSatKHR\0" // IR(37252, 14)
  "SUDotAccSat\0" // IR(37266, 12)
  "SUDotAccSatKHR\0" // IR(37278, 15)
  "TypeCooperativeMatrixKHR\0" // IR(37293, 25)
  "CooperativeMatrixLoadKHR\0" // IR(37318, 25)
  "CooperativeMatrixStoreKHR\0" // IR(37343, 26)
  "SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS\0" // IR(37369, 54)
  "CooperativeMatrixMulAddKHR\0" // IR(37423, 27)
  "CooperativeMatrixLengthKHR\0" // IR(37450, 27)
  "ConstantCompositeReplicateEXT\0" // IR(37477, 30)
  "SpecConstantCompositeReplicateEXT\0" // IR(37507, 34)
  "CompositeConstructReplicateEXT\0" // IR(37541, 31)
  "TypeRayQueryKHR\0" // IR(37572, 16)
  "RayQueryInitializeKHR\0" // IR(37588, 22)
  "RayQueryTerminateKHR\0" // IR(37610, 21)
  "RayQueryGenerateIntersectionKHR\0" // IR(37631, 32)
  "RayQueryConfirmIntersectionKHR\0" // IR(37663, 31)
  "RayQueryProceedKHR\0" // IR(37694, 19)
  "RayQueryGetIntersectionTypeKHR\0" // IR(37713, 31)
  "ImageSampleWeightedQCOM\0" // IR(37744, 24)
  "ImageBoxFilterQCOM\0" // IR(37768, 19)
  "ImageBlockMatchSSDQCOM\0" // IR(37787, 23)
  "ImageBlockMatchSADQCOM\0" // IR(37810, 23)
  "BitCastArrayQCOM\0" // IR(37833, 17)
  "ImageBlockMatchWindowSSDQCOM\0" // IR(37850, 29)
  "ImageBlockMatchWindowSADQCOM\0" // IR(37879, 29)
  "ImageBlockMatchGatherSSDQCOM\0" // IR(37908, 29)
  "ImageBlockMatchGatherSADQCOM\0" // IR(37937, 29)
  "CompositeConstructCoopMatQCOM\0" // IR(37966, 30)
  "CompositeExtractCoopMatQCOM\0" // IR(37996, 28)
  "ExtractSubArrayQCOM\0" // IR(38024, 20)
  "ImageGatherQCOM\0" // IR(38044, 16)
  "GroupIAddNonUniformAMD\0" // IR(38060, 23)
  "GroupFAddNonUniformAMD\0" // IR(38083, 23)
  "GroupFMinNonUniformAMD\0" // IR(38106, 23)
  "GroupUMinNonUniformAMD\0" // IR(38129, 23)
  "GroupSMinNonUniformAMD\0" // IR(38152, 23)
  "GroupFMaxNonUniformAMD\0" // IR(38175, 23)
  "GroupUMaxNonUniformAMD\0" // IR(38198, 23)
  "GroupSMaxNonUniformAMD\0" // IR(38221, 23)
  "FragmentMaskFetchAMD\0" // IR(38244, 21)
  "FragmentFetchAMD\0" // IR(38265, 17)
  "ReadClockKHR\0" // IR(38282, 13)
  "AllocateNodePayloadsAMDX\0" // IR(38295, 25)
  "EnqueueNodePayloadsAMDX\0" // IR(38320, 24)
  "TypeNodePayloadArrayAMDX\0" // IR(38344, 25)
  "FinishWritingNodePayloadAMDX\0" // IR(38369, 29)
  "NodePayloadArrayLengthAMDX\0" // IR(38398, 27)
  "IsNodePayloadValidAMDX\0" // IR(38425, 23)
  "ConstantStringAMDX\0" // IR(38448, 19)
  "SpecConstantStringAMDX\0" // IR(38467, 23)
  "GroupNonUniformQuadAllKHR\0" // IR(38490, 26)
  "GroupNonUniformQuadAnyKHR\0" // IR(38516, 26)
  "TypeBufferEXT\0" // IR(38542, 14)
  "BufferPointerEXT\0" // IR(38556, 17)
  "UntypedImageTexelPointerEXT\0" // IR(38573, 28)
  "MemberDecorateIdEXT\0" // IR(38601, 20)
  "ConstantSizeOfEXT\0" // IR(38621, 18)
  "SpecConstantDataKHR\0" // IR(38639, 20)
  "PoisonKHR\0" // IR(38659, 10)
  "FreezeKHR\0" // IR(38669, 10)
  "GetInstanceCustomIndexAtLevelAMDX\0" // IR(38679, 34)
  "GetInstanceIdAtLevelAMDX\0" // IR(38713, 25)
  "GetObjectToWorldAtLevelAMDX\0" // IR(38738, 28)
  "GetWorldToObjectAtLevelAMDX\0" // IR(38766, 28)
  "RayQueryGetIntersectionInstanceLevelAMDX\0" // IR(38794, 41)
  "RayQueryGetIntersectionInstanceCustomIndexAtLevelAMDX\0" // IR(38835, 54)
  "RayQueryGetIntersectionInstanceIdAtLevelAMDX\0" // IR(38889, 45)
  "RayQueryGetIntersectionObjectToWorldAtLevelAMDX\0" // IR(38934, 48)
  "RayQueryGetIntersectionWorldToObjectAtLevelAMDX\0" // IR(38982, 48)
  "HitObjectRecordHitMotionNV\0" // IR(39030, 27)
  "HitObjectRecordHitWithIndexMotionNV\0" // IR(39057, 36)
  "HitObjectRecordMissMotionNV\0" // IR(39093, 28)
  "HitObjectGetWorldToObjectNV\0" // IR(39121, 28)
  "HitObjectGetObjectToWorldNV\0" // IR(39149, 28)
  "HitObjectGetObjectRayDirectionNV\0" // IR(39177, 33)
  "HitObjectGetObjectRayOriginNV\0" // IR(39210, 30)
  "HitObjectTraceRayMotionNV\0" // IR(39240, 26)
  "HitObjectGetShaderRecordBufferHandleNV\0" // IR(39266, 39)
  "HitObjectGetShaderBindingTableRecordIndexNV\0" // IR(39305, 44)
  "HitObjectRecordEmptyNV\0" // IR(39349, 23)
  "HitObjectTraceRayNV\0" // IR(39372, 20)
  "HitObjectRecordHitNV\0" // IR(39392, 21)
  "HitObjectRecordHitWithIndexNV\0" // IR(39413, 30)
  "HitObjectRecordMissNV\0" // IR(39443, 22)
  "HitObjectExecuteShaderNV\0" // IR(39465, 25)
  "HitObjectGetCurrentTimeNV\0" // IR(39490, 26)
  "HitObjectGetAttributesNV\0" // IR(39516, 25)
  "HitObjectGetHitKindNV\0" // IR(39541, 22)
  "HitObjectGetPrimitiveIndexNV\0" // IR(39563, 29)
  "HitObjectGetGeometryIndexNV\0" // IR(39592, 28)
  "HitObjectGetInstanceIdNV\0" // IR(39620, 25)
  "HitObjectGetInstanceCustomIndexNV\0" // IR(39645, 34)
  "HitObjectGetWorldRayDirectionNV\0" // IR(39679, 32)
  "HitObjectGetWorldRayOriginNV\0" // IR(39711, 29)
  "HitObjectGetRayTMaxNV\0" // IR(39740, 22)
  "HitObjectGetRayTMinNV\0" // IR(39762, 22)
  "HitObjectIsEmptyNV\0" // IR(39784, 19)
  "HitObjectIsHitNV\0" // IR(39803, 17)
  "HitObjectIsMissNV\0" // IR(39820, 18)
  "ReorderThreadWithHitObjectNV\0" // IR(39838, 29)
  "ReorderThreadWithHintNV\0" // IR(39867, 24)
  "TypeHitObjectNV\0" // IR(39891, 16)
  "ImageSampleFootprintNV\0" // IR(39907, 23)
  "TypeVectorIdEXT\0" // IR(39930, 16)
  "TypeCooperativeVectorNV\0" // IR(39946, 24)
  "CooperativeVectorMatrixMulNV\0" // IR(39970, 29)
  "CooperativeVectorOuterProductAccumulateNV\0" // IR(39999, 42)
  "CooperativeVectorReduceSumAccumulateNV\0" // IR(40041, 39)
  "CooperativeVectorMatrixMulAddNV\0" // IR(40080, 32)
  "CooperativeMatrixConvertUseEXT\0" // IR(40112, 31)
  "CooperativeMatrixConvertNV\0" // IR(40143, 27)
  "EmitMeshTasksEXT\0" // IR(40170, 17)
  "SetMeshOutputsEXT\0" // IR(40187, 18)
  "GroupNonUniformPartitionEXT\0" // IR(40205, 28)
  "GroupNonUniformPartitionNV\0" // IR(40233, 27)
  "WritePackedPrimitiveIndices4x8NV\0" // IR(40260, 33)
  "FetchMicroTriangleVertexPositionNV\0" // IR(40293, 35)
  "FetchMicroTriangleVertexBarycentricNV\0" // IR(40328, 38)
  "CooperativeVectorLoadNV\0" // IR(40366, 24)
  "CooperativeVectorStoreNV\0" // IR(40390, 25)
  "HitObjectRecordFromQueryEXT\0" // IR(40415, 28)
  "HitObjectRecordMissEXT\0" // IR(40443, 23)
  "HitObjectRecordMissMotionEXT\0" // IR(40466, 29)
  "HitObjectGetIntersectionTriangleVertexPositionsEXT\0" // IR(40495, 51)
  "HitObjectGetRayFlagsEXT\0" // IR(40546, 24)
  "HitObjectSetShaderBindingTableRecordIndexEXT\0" // IR(40570, 45)
  "HitObjectReorderExecuteShaderEXT\0" // IR(40615, 33)
  "HitObjectTraceReorderExecuteEXT\0" // IR(40648, 32)
  "HitObjectTraceMotionReorderExecuteEXT\0" // IR(40680, 38)
  "TypeHitObjectEXT\0" // IR(40718, 17)
  "ReorderThreadWithHintEXT\0" // IR(40735, 25)
  "ReorderThreadWithHitObjectEXT\0" // IR(40760, 30)
  "HitObjectTraceRayEXT\0" // IR(40790, 21)
  "HitObjectTraceRayMotionEXT\0" // IR(40811, 27)
  "HitObjectRecordEmptyEXT\0" // IR(40838, 24)
  "HitObjectExecuteShaderEXT\0" // IR(40862, 26)
  "HitObjectGetCurrentTimeEXT\0" // IR(40888, 27)
  "HitObjectGetAttributesEXT\0" // IR(40915, 26)
  "HitObjectGetHitKindEXT\0" // IR(40941, 23)
  "HitObjectGetPrimitiveIndexEXT\0" // IR(40964, 30)
  "HitObjectGetGeometryIndexEXT\0" // IR(40994, 29)
  "HitObjectGetInstanceIdEXT\0" // IR(41023, 26)
  "HitObjectGetInstanceCustomIndexEXT\0" // IR(41049, 35)
  "HitObjectGetObjectRayOriginEXT\0" // IR(41084, 31)
  "HitObjectGetObjectRayDirectionEXT\0" // IR(41115, 34)
  "HitObjectGetWorldRayDirectionEXT\0" // IR(41149, 33)
  "HitObjectGetWorldRayOriginEXT\0" // IR(41182, 30)
  "HitObjectGetObjectToWorldEXT\0" // IR(41212, 29)
  "HitObjectGetWorldToObjectEXT\0" // IR(41241, 29)
  "HitObjectGetRayTMaxEXT\0" // IR(41270, 23)
  "ReportIntersectionKHR\0" // IR(41293, 22)
  "ReportIntersectionNV\0" // IR(41315, 21)
  "IgnoreIntersectionNV\0" // IR(41336, 21)
  "TerminateRayNV\0" // IR(41357, 15)
  "TraceNV\0" // IR(41372, 8)
  "TraceMotionNV\0" // IR(41380, 14)
  "TraceRayMotionNV\0" // IR(41394, 17)
  "RayQueryGetIntersectionTriangleVertexPositionsKHR\0" // IR(41411, 50)
  "TypeAccelerationStructureKHR\0" // IR(41461, 29)
  "TypeAccelerationStructureNV\0" // IR(41490, 28)
  "ExecuteCallableNV\0" // IR(41518, 18)
  "RayQueryGetIntersectionClusterIdNV\0" // IR(41536, 35)
  "RayQueryGetClusterIdNV\0" // IR(41571, 23)
  "HitObjectGetClusterIdNV\0" // IR(41594, 24)
  "HitObjectGetRayTMinEXT\0" // IR(41618, 23)
  "HitObjectGetShaderBindingTableRecordIndexEXT\0" // IR(41641, 45)
  "HitObjectGetShaderRecordBufferHandleEXT\0" // IR(41686, 40)
  "HitObjectIsEmptyEXT\0" // IR(41726, 20)
  "HitObjectIsHitEXT\0" // IR(41746, 18)
  "HitObjectIsMissEXT\0" // IR(41764, 19)
  "TypeCooperativeMatrixNV\0" // IR(41783, 24)
  "CooperativeMatrixLoadNV\0" // IR(41807, 24)
  "CooperativeMatrixStoreNV\0" // IR(41831, 25)
  "CooperativeMatrixMulAddNV\0" // IR(41856, 26)
  "CooperativeMatrixLengthNV\0" // IR(41882, 26)
  "BeginInvocationInterlockEXT\0" // IR(41908, 28)
  "EndInvocationInterlockEXT\0" // IR(41936, 26)
  "SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE\0" // IR(41962, 43)
  "CooperativeMatrixReduceEXT\0" // IR(42005, 27)
  "CooperativeMatrixReduceNV\0" // IR(42032, 26)
  "SPV_OPERAND_TYPE_MEMORY_ACCESS\0" // IR(42058, 31)
  "SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS\0" // IR(42089, 44)
  "CooperativeMatrixLoadTensorNV\0" // IR(42133, 30)
  "CooperativeMatrixStoreTensorNV\0" // IR(42163, 31)
  "CooperativeMatrixPerElementOpEXT\0" // IR(42194, 33)
  "CooperativeMatrixPerElementOpNV\0" // IR(42227, 32)
  "TypeTensorLayoutNV\0" // IR(42259, 19)
  "TypeTensorViewNV\0" // IR(42278, 17)
  "CreateTensorLayoutNV\0" // IR(42295, 21)
  "TensorLayoutSetDimensionNV\0" // IR(42316, 27)
  "TensorLayoutSetStrideNV\0" // IR(42343, 24)
  "TensorLayoutSliceNV\0" // IR(42367, 20)
  "TensorLayoutSetClampValueNV\0" // IR(42387, 28)
  "CreateTensorViewNV\0" // IR(42415, 19)
  "TensorViewSetDimensionNV\0" // IR(42434, 25)
  "TensorViewSetStrideNV\0" // IR(42459, 22)
  "IsHelperInvocationEXT\0" // IR(42481, 22)
  "TensorViewSetClipNV\0" // IR(42503, 20)
  "TensorLayoutSetBlockSizeNV\0" // IR(42523, 27)
  "CooperativeMatrixTransposeNV\0" // IR(42550, 29)
  "ConvertUToImageNV\0" // IR(42579, 18)
  "ConvertUToSamplerNV\0" // IR(42597, 20)
  "ConvertImageToUNV\0" // IR(42617, 18)
  "ConvertSamplerToUNV\0" // IR(42635, 20)
  "ConvertUToSampledImageNV\0" // IR(42655, 25)
  "ConvertSampledImageToUNV\0" // IR(42680, 25)
  "SamplerImageAddressingModeNV\0" // IR(42705, 29)
  "SPV_OPERAND_TYPE_OPTIONAL_RAW_ACCESS_CHAIN_OPERANDS\0" // IR(42734, 52)
  "RawAccessChainNV\0" // IR(42786, 17)
  "RayQueryGetIntersectionSpherePositionNV\0" // IR(42803, 40)
  "RayQueryGetIntersectionSphereRadiusNV\0" // IR(42843, 38)
  "RayQueryGetIntersectionLSSPositionsNV\0" // IR(42881, 38)
  "RayQueryGetIntersectionLSSRadiiNV\0" // IR(42919, 34)
  "RayQueryGetIntersectionLSSHitValueNV\0" // IR(42953, 37)
  "HitObjectGetSpherePositionNV\0" // IR(42990, 29)
  "HitObjectGetSphereRadiusNV\0" // IR(43019, 27)
  "HitObjectGetLSSPositionsNV\0" // IR(43046, 27)
  "HitObjectGetLSSRadiiNV\0" // IR(43073, 23)
  "HitObjectIsSphereHitNV\0" // IR(43096, 23)
  "HitObjectIsLSSHitNV\0" // IR(43119, 20)
  "RayQueryIsSphereHitNV\0" // IR(43139, 22)
  "RayQueryIsLSSHitNV\0" // IR(43161, 19)
  "SubgroupShuffleDownINTEL\0" // IR(43180, 25)
  "SubgroupShuffleUpINTEL\0" // IR(43205, 23)
  "SubgroupShuffleXorINTEL\0" // IR(43228, 24)
  "SubgroupBlockReadINTEL\0" // IR(43252, 23)
  "SubgroupBlockWriteINTEL\0" // IR(43275, 24)
  "SubgroupImageBlockReadINTEL\0" // IR(43299, 28)
  "SubgroupImageBlockWriteINTEL\0" // IR(43327, 29)
  "SubgroupImageMediaBlockReadINTEL\0" // IR(43356, 33)
  "SubgroupImageMediaBlockWriteINTEL\0" // IR(43389, 34)
  "UCountLeadingZerosINTEL\0" // IR(43423, 24)
  "UCountTrailingZerosINTEL\0" // IR(43447, 25)
  "AbsISubINTEL\0" // IR(43472, 13)
  "AbsUSubINTEL\0" // IR(43485, 13)
  "IAddSatINTEL\0" // IR(43498, 13)
  "UAddSatINTEL\0" // IR(43511, 13)
  "IAverageINTEL\0" // IR(43524, 14)
  "UAverageINTEL\0" // IR(43538, 14)
  "IAverageRoundedINTEL\0" // IR(43552, 21)
  "UAverageRoundedINTEL\0" // IR(43573, 21)
  "ISubSatINTEL\0" // IR(43594, 13)
  "USubSatINTEL\0" // IR(43607, 13)
  "IMul32x16INTEL\0" // IR(43620, 15)
  "UMul32x16INTEL\0" // IR(43635, 15)
  "ConstantFunctionPointerINTEL\0" // IR(43650, 29)
  "FunctionPointerCallINTEL\0" // IR(43679, 25)
  "AsmTargetINTEL\0" // IR(43704, 15)
  "AsmCallINTEL\0" // IR(43719, 13)
  "AtomicFMinEXT\0" // IR(43732, 14)
  "AtomicFMaxEXT\0" // IR(43746, 14)
  "AssumeTrueKHR\0" // IR(43760, 14)
  "ExpectKHR\0" // IR(43774, 10)
  "DecorateString\0" // IR(43784, 15)
  "DecorateStringGOOGLE\0" // IR(43799, 21)
  "MemberDecorateString\0" // IR(43820, 21)
  "MemberDecorateStringGOOGLE\0" // IR(43841, 27)
  "VmeImageINTEL\0" // IR(43868, 14)
  "TypeVmeImageINTEL\0" // IR(43882, 18)
  "TypeAvcImePayloadINTEL\0" // IR(43900, 23)
  "TypeAvcRefPayloadINTEL\0" // IR(43923, 23)
  "TypeAvcSicPayloadINTEL\0" // IR(43946, 23)
  "TypeAvcMcePayloadINTEL\0" // IR(43969, 23)
  "TypeAvcMceResultINTEL\0" // IR(43992, 22)
  "TypeAvcImeResultINTEL\0" // IR(44014, 22)
  "TypeAvcImeResultSingleReferenceStreamoutINTEL\0" // IR(44036, 46)
  "TypeAvcImeResultDualReferenceStreamoutINTEL\0" // IR(44082, 44)
  "TypeAvcImeSingleReferenceStreaminINTEL\0" // IR(44126, 39)
  "TypeAvcImeDualReferenceStreaminINTEL\0" // IR(44165, 37)
  "TypeAvcRefResultINTEL\0" // IR(44202, 22)
  "TypeAvcSicResultINTEL\0" // IR(44224, 22)
  "SubgroupAvcMceGetDefaultInterBaseMultiReferencePenaltyINTEL\0" // IR(44246, 60)
  "SubgroupAvcMceSetInterBaseMultiReferencePenaltyINTEL\0" // IR(44306, 53)
  "SubgroupAvcMceGetDefaultInterShapePenaltyINTEL\0" // IR(44359, 47)
  "SubgroupAvcMceSetInterShapePenaltyINTEL\0" // IR(44406, 40)
  "SubgroupAvcMceGetDefaultInterDirectionPenaltyINTEL\0" // IR(44446, 51)
  "SubgroupAvcMceSetInterDirectionPenaltyINTEL\0" // IR(44497, 44)
  "SubgroupAvcMceGetDefaultIntraLumaShapePenaltyINTEL\0" // IR(44541, 51)
  "SubgroupAvcMceGetDefaultInterMotionVectorCostTableINTEL\0" // IR(44592, 56)
  "SubgroupAvcMceGetDefaultHighPenaltyCostTableINTEL\0" // IR(44648, 50)
  "SubgroupAvcMceGetDefaultMediumPenaltyCostTableINTEL\0" // IR(44698, 52)
  "SubgroupAvcMceGetDefaultLowPenaltyCostTableINTEL\0" // IR(44750, 49)
  "SubgroupAvcMceSetMotionVectorCostFunctionINTEL\0" // IR(44799, 47)
  "SubgroupAvcMceGetDefaultIntraLumaModePenaltyINTEL\0" // IR(44846, 50)
  "SubgroupAvcMceGetDefaultNonDcLumaIntraPenaltyINTEL\0" // IR(44896, 51)
  "SubgroupAvcMceGetDefaultIntraChromaModeBasePenaltyINTEL\0" // IR(44947, 56)
  "SubgroupAvcMceSetAcOnlyHaarINTEL\0" // IR(45003, 33)
  "SubgroupAvcMceSetSourceInterlacedFieldPolarityINTEL\0" // IR(45036, 52)
  "SubgroupAvcMceSetSingleReferenceInterlacedFieldPolarityINTEL\0" // IR(45088, 61)
  "SubgroupAvcMceSetDualReferenceInterlacedFieldPolaritiesINTEL\0" // IR(45149, 61)
  "SubgroupAvcMceConvertToImePayloadINTEL\0" // IR(45210, 39)
  "SubgroupAvcMceConvertToImeResultINTEL\0" // IR(45249, 38)
  "SubgroupAvcMceConvertToRefPayloadINTEL\0" // IR(45287, 39)
  "SubgroupAvcMceConvertToRefResultINTEL\0" // IR(45326, 38)
  "SubgroupAvcMceConvertToSicPayloadINTEL\0" // IR(45364, 39)
  "SubgroupAvcMceConvertToSicResultINTEL\0" // IR(45403, 38)
  "SubgroupAvcMceGetMotionVectorsINTEL\0" // IR(45441, 36)
  "SubgroupAvcMceGetInterDistortionsINTEL\0" // IR(45477, 39)
  "SubgroupAvcMceGetBestInterDistortionsINTEL\0" // IR(45516, 43)
  "SubgroupAvcMceGetInterMajorShapeINTEL\0" // IR(45559, 38)
  "SubgroupAvcMceGetInterMinorShapeINTEL\0" // IR(45597, 38)
  "SubgroupAvcMceGetInterDirectionsINTEL\0" // IR(45635, 38)
  "SubgroupAvcMceGetInterMotionVectorCountINTEL\0" // IR(45673, 45)
  "SubgroupAvcMceGetInterReferenceIdsINTEL\0" // IR(45718, 40)
  "SubgroupAvcMceGetInterReferenceInterlacedFieldPolaritiesINTEL\0" // IR(45758, 62)
  "SubgroupAvcImeInitializeINTEL\0" // IR(45820, 30)
  "SubgroupAvcImeSetSingleReferenceINTEL\0" // IR(45850, 38)
  "SubgroupAvcImeSetDualReferenceINTEL\0" // IR(45888, 36)
  "SubgroupAvcImeRefWindowSizeINTEL\0" // IR(45924, 33)
  "SubgroupAvcImeAdjustRefOffsetINTEL\0" // IR(45957, 35)
  "SubgroupAvcImeConvertToMcePayloadINTEL\0" // IR(45992, 39)
  "SubgroupAvcImeSetMaxMotionVectorCountINTEL\0" // IR(46031, 43)
  "SubgroupAvcImeSetUnidirectionalMixDisableINTEL\0" // IR(46074, 47)
  "SubgroupAvcImeSetEarlySearchTerminationThresholdINTEL\0" // IR(46121, 54)
  "SubgroupAvcImeSetWeightedSadINTEL\0" // IR(46175, 34)
  "SubgroupAvcImeEvaluateWithSingleReferenceINTEL\0" // IR(46209, 47)
  "SubgroupAvcImeEvaluateWithDualReferenceINTEL\0" // IR(46256, 45)
  "SubgroupAvcImeEvaluateWithSingleReferenceStreaminINTEL\0" // IR(46301, 55)
  "SubgroupAvcImeEvaluateWithDualReferenceStreaminINTEL\0" // IR(46356, 53)
  "SubgroupAvcImeEvaluateWithSingleReferenceStreamoutINTEL\0" // IR(46409, 56)
  "SubgroupAvcImeEvaluateWithDualReferenceStreamoutINTEL\0" // IR(46465, 54)
  "SubgroupAvcImeEvaluateWithSingleReferenceStreaminoutINTEL\0" // IR(46519, 58)
  "SubgroupAvcImeEvaluateWithDualReferenceStreaminoutINTEL\0" // IR(46577, 56)
  "SubgroupAvcImeConvertToMceResultINTEL\0" // IR(46633, 38)
  "SubgroupAvcImeGetSingleReferenceStreaminINTEL\0" // IR(46671, 46)
  "SubgroupAvcImeGetDualReferenceStreaminINTEL\0" // IR(46717, 44)
  "SubgroupAvcImeStripSingleReferenceStreamoutINTEL\0" // IR(46761, 49)
  "SubgroupAvcImeStripDualReferenceStreamoutINTEL\0" // IR(46810, 47)
  "SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeMotionVectorsINTEL\0" // IR(46857, 70)
  "SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeDistortionsINTEL\0" // IR(46927, 68)
  "SubgroupAvcImeGetStreamoutSingleReferenceMajorShapeReferenceIdsINTEL\0" // IR(46995, 69)
  "SubgroupAvcImeGetStreamoutDualReferenceMajorShapeMotionVectorsINTEL\0" // IR(47064, 68)
  "SubgroupAvcImeGetStreamoutDualReferenceMajorShapeDistortionsINTEL\0" // IR(47132, 66)
  "SubgroupAvcImeGetStreamoutDualReferenceMajorShapeReferenceIdsINTEL\0" // IR(47198, 67)
  "SubgroupAvcImeGetBorderReachedINTEL\0" // IR(47265, 36)
  "SubgroupAvcImeGetTruncatedSearchIndicationINTEL\0" // IR(47301, 48)
  "SubgroupAvcImeGetUnidirectionalEarlySearchTerminationINTEL\0" // IR(47349, 59)
  "SubgroupAvcImeGetWeightingPatternMinimumMotionVectorINTEL\0" // IR(47408, 58)
  "SubgroupAvcImeGetWeightingPatternMinimumDistortionINTEL\0" // IR(47466, 56)
  "SubgroupAvcFmeInitializeINTEL\0" // IR(47522, 30)
  "SubgroupAvcBmeInitializeINTEL\0" // IR(47552, 30)
  "SubgroupAvcRefConvertToMcePayloadINTEL\0" // IR(47582, 39)
  "SubgroupAvcRefSetBidirectionalMixDisableINTEL\0" // IR(47621, 46)
  "SubgroupAvcRefSetBilinearFilterEnableINTEL\0" // IR(47667, 43)
  "SubgroupAvcRefEvaluateWithSingleReferenceINTEL\0" // IR(47710, 47)
  "SubgroupAvcRefEvaluateWithDualReferenceINTEL\0" // IR(47757, 45)
  "SubgroupAvcRefEvaluateWithMultiReferenceINTEL\0" // IR(47802, 46)
  "SubgroupAvcRefEvaluateWithMultiReferenceInterlacedINTEL\0" // IR(47848, 56)
  "SubgroupAvcRefConvertToMceResultINTEL\0" // IR(47904, 38)
  "SubgroupAvcSicInitializeINTEL\0" // IR(47942, 30)
  "SubgroupAvcSicConfigureSkcINTEL\0" // IR(47972, 32)
  "SubgroupAvcSicConfigureIpeLumaINTEL\0" // IR(48004, 36)
  "SubgroupAvcSicConfigureIpeLumaChromaINTEL\0" // IR(48040, 42)
  "SubgroupAvcSicGetMotionVectorMaskINTEL\0" // IR(48082, 39)
  "SubgroupAvcSicConvertToMcePayloadINTEL\0" // IR(48121, 39)
  "SubgroupAvcSicSetIntraLumaShapePenaltyINTEL\0" // IR(48160, 44)
  "SubgroupAvcSicSetIntraLumaModeCostFunctionINTEL\0" // IR(48204, 48)
  "SubgroupAvcSicSetIntraChromaModeCostFunctionINTEL\0" // IR(48252, 50)
  "SubgroupAvcSicSetBilinearFilterEnableINTEL\0" // IR(48302, 43)
  "SubgroupAvcSicSetSkcForwardTransformEnableINTEL\0" // IR(48345, 48)
  "SubgroupAvcSicSetBlockBasedRawSkipSadINTEL\0" // IR(48393, 43)
  "SubgroupAvcSicEvaluateIpeINTEL\0" // IR(48436, 31)
  "SubgroupAvcSicEvaluateWithSingleReferenceINTEL\0" // IR(48467, 47)
  "SubgroupAvcSicEvaluateWithDualReferenceINTEL\0" // IR(48514, 45)
  "SubgroupAvcSicEvaluateWithMultiReferenceINTEL\0" // IR(48559, 46)
  "SubgroupAvcSicEvaluateWithMultiReferenceInterlacedINTEL\0" // IR(48605, 56)
  "SubgroupAvcSicConvertToMceResultINTEL\0" // IR(48661, 38)
  "SubgroupAvcSicGetIpeLumaShapeINTEL\0" // IR(48699, 35)
  "SubgroupAvcSicGetBestIpeLumaDistortionINTEL\0" // IR(48734, 44)
  "SubgroupAvcSicGetBestIpeChromaDistortionINTEL\0" // IR(48778, 46)
  "SubgroupAvcSicGetPackedIpeLumaModesINTEL\0" // IR(48824, 41)
  "SubgroupAvcSicGetIpeChromaModeINTEL\0" // IR(48865, 36)
  "SubgroupAvcSicGetPackedSkcLumaCountThresholdINTEL\0" // IR(48901, 50)
  "SubgroupAvcSicGetPackedSkcLumaSumThresholdINTEL\0" // IR(48951, 48)
  "SubgroupAvcSicGetInterRawSadsINTEL\0" // IR(48999, 35)
  "SaveMemoryINTEL\0" // IR(49034, 16)
  "RestoreMemoryINTEL\0" // IR(49050, 19)
  "ArbitraryFloatSinCosPiALTERA\0" // IR(49069, 29)
  "ArbitraryFloatSinCosPiINTEL\0" // IR(49098, 28)
  "ArbitraryFloatCastALTERA\0" // IR(49126, 25)
  "ArbitraryFloatCastINTEL\0" // IR(49151, 24)
  "ArbitraryFloatCastFromIntALTERA\0" // IR(49175, 32)
  "ArbitraryFloatCastFromIntINTEL\0" // IR(49207, 31)
  "ArbitraryFloatCastToIntALTERA\0" // IR(49238, 30)
  "ArbitraryFloatCastToIntINTEL\0" // IR(49268, 29)
  "ArbitraryFloatAddALTERA\0" // IR(49297, 24)
  "ArbitraryFloatAddINTEL\0" // IR(49321, 23)
  "ArbitraryFloatSubALTERA\0" // IR(49344, 24)
  "ArbitraryFloatSubINTEL\0" // IR(49368, 23)
  "ArbitraryFloatMulALTERA\0" // IR(49391, 24)
  "ArbitraryFloatMulINTEL\0" // IR(49415, 23)
  "ArbitraryFloatDivALTERA\0" // IR(49438, 24)
  "ArbitraryFloatDivINTEL\0" // IR(49462, 23)
  "ArbitraryFloatGTALTERA\0" // IR(49485, 23)
  "ArbitraryFloatGTINTEL\0" // IR(49508, 22)
  "ArbitraryFloatGEALTERA\0" // IR(49530, 23)
  "ArbitraryFloatGEINTEL\0" // IR(49553, 22)
  "ArbitraryFloatLTALTERA\0" // IR(49575, 23)
  "ArbitraryFloatLTINTEL\0" // IR(49598, 22)
  "ArbitraryFloatLEALTERA\0" // IR(49620, 23)
  "ArbitraryFloatLEINTEL\0" // IR(49643, 22)
  "ArbitraryFloatEQALTERA\0" // IR(49665, 23)
  "ArbitraryFloatEQINTEL\0" // IR(49688, 22)
  "ArbitraryFloatRecipALTERA\0" // IR(49710, 26)
  "ArbitraryFloatRecipINTEL\0" // IR(49736, 25)
  "ArbitraryFloatRSqrtALTERA\0" // IR(49761, 26)
  "ArbitraryFloatRSqrtINTEL\0" // IR(49787, 25)
  "ArbitraryFloatCbrtALTERA\0" // IR(49812, 25)
  "ArbitraryFloatCbrtINTEL\0" // IR(49837, 24)
  "ArbitraryFloatHypotALTERA\0" // IR(49861, 26)
  "ArbitraryFloatHypotINTEL\0" // IR(49887, 25)
  "ArbitraryFloatSqrtALTERA\0" // IR(49912, 25)
  "ArbitraryFloatSqrtINTEL\0" // IR(49937, 24)
  "ArbitraryFloatLogINTEL\0" // IR(49961, 23)
  "ArbitraryFloatLog2INTEL\0" // IR(49984, 24)
  "ArbitraryFloatLog10INTEL\0" // IR(50008, 25)
  "ArbitraryFloatLog1pINTEL\0" // IR(50033, 25)
  "ArbitraryFloatExpINTEL\0" // IR(50058, 23)
  "ArbitraryFloatExp2INTEL\0" // IR(50081, 24)
  "ArbitraryFloatExp10INTEL\0" // IR(50105, 25)
  "ArbitraryFloatExpm1INTEL\0" // IR(50130, 25)
  "ArbitraryFloatSinINTEL\0" // IR(50155, 23)
  "ArbitraryFloatCosINTEL\0" // IR(50178, 23)
  "ArbitraryFloatSinCosINTEL\0" // IR(50201, 26)
  "ArbitraryFloatSinPiINTEL\0" // IR(50227, 25)
  "ArbitraryFloatCosPiINTEL\0" // IR(50252, 25)
  "ArbitraryFloatASinINTEL\0" // IR(50277, 24)
  "ArbitraryFloatASinPiINTEL\0" // IR(50301, 26)
  "ArbitraryFloatACosINTEL\0" // IR(50327, 24)
  "ArbitraryFloatACosPiINTEL\0" // IR(50351, 26)
  "ArbitraryFloatATanINTEL\0" // IR(50377, 24)
  "ArbitraryFloatATanPiINTEL\0" // IR(50401, 26)
  "ArbitraryFloatATan2INTEL\0" // IR(50427, 25)
  "ArbitraryFloatPowINTEL\0" // IR(50452, 23)
  "ArbitraryFloatPowRINTEL\0" // IR(50475, 24)
  "ArbitraryFloatPowNINTEL\0" // IR(50499, 24)
  "LoopControlINTEL\0" // IR(50523, 17)
  "AliasDomainDeclINTEL\0" // IR(50540, 21)
  "AliasScopeDeclINTEL\0" // IR(50561, 20)
  "AliasScopeListDeclINTEL\0" // IR(50581, 24)
  "FixedSqrtALTERA\0" // IR(50605, 16)
  "FixedSqrtINTEL\0" // IR(50621, 15)
  "FixedRecipALTERA\0" // IR(50636, 17)
  "FixedRecipINTEL\0" // IR(50653, 16)
  "FixedRsqrtALTERA\0" // IR(50669, 17)
  "FixedRsqrtINTEL\0" // IR(50686, 16)
  "FixedSinALTERA\0" // IR(50702, 15)
  "FixedSinINTEL\0" // IR(50717, 14)
  "FixedCosALTERA\0" // IR(50731, 15)
  "FixedCosINTEL\0" // IR(50746, 14)
  "FixedSinCosALTERA\0" // IR(50760, 18)
  "FixedSinCosINTEL\0" // IR(50778, 17)
  "FixedSinPiALTERA\0" // IR(50795, 17)
  "FixedSinPiINTEL\0" // IR(50812, 16)
  "FixedCosPiALTERA\0" // IR(50828, 17)
  "FixedCosPiINTEL\0" // IR(50845, 16)
  "FixedSinCosPiALTERA\0" // IR(50861, 20)
  "FixedSinCosPiINTEL\0" // IR(50881, 19)
  "FixedLogALTERA\0" // IR(50900, 15)
  "FixedLogINTEL\0" // IR(50915, 14)
  "FixedExpALTERA\0" // IR(50929, 15)
  "FixedExpINTEL\0" // IR(50944, 14)
  "PtrCastToCrossWorkgroupALTERA\0" // IR(50958, 30)
  "PtrCastToCrossWorkgroupINTEL\0" // IR(50988, 29)
  "CrossWorkgroupCastToPtrALTERA\0" // IR(51017, 30)
  "CrossWorkgroupCastToPtrINTEL\0" // IR(51047, 29)
  "ReadPipeBlockingALTERA\0" // IR(51076, 23)
  "ReadPipeBlockingINTEL\0" // IR(51099, 22)
  "WritePipeBlockingALTERA\0" // IR(51121, 24)
  "WritePipeBlockingINTEL\0" // IR(51145, 23)
  "RayQueryGetRayTMinKHR\0" // IR(51168, 22)
  "RayQueryGetRayFlagsKHR\0" // IR(51190, 23)
  "RayQueryGetIntersectionTKHR\0" // IR(51213, 28)
  "RayQueryGetIntersectionInstanceCustomIndexKHR\0" // IR(51241, 46)
  "RayQueryGetIntersectionInstanceIdKHR\0" // IR(51287, 37)
  "RayQueryGetIntersectionInstanceShaderBindingTableRecordOffsetKHR\0" // IR(51324, 65)
  "RayQueryGetIntersectionGeometryIndexKHR\0" // IR(51389, 40)
  "RayQueryGetIntersectionPrimitiveIndexKHR\0" // IR(51429, 41)
  "RayQueryGetIntersectionBarycentricsKHR\0" // IR(51470, 39)
  "RayQueryGetIntersectionFrontFaceKHR\0" // IR(51509, 36)
  "RayQueryGetIntersectionCandidateAABBOpaqueKHR\0" // IR(51545, 46)
  "RayQueryGetIntersectionObjectRayDirectionKHR\0" // IR(51591, 45)
  "RayQueryGetIntersectionObjectRayOriginKHR\0" // IR(51636, 42)
  "RayQueryGetWorldRayDirectionKHR\0" // IR(51678, 32)
  "RayQueryGetWorldRayOriginKHR\0" // IR(51710, 29)
  "RayQueryGetIntersectionObjectToWorldKHR\0" // IR(51739, 40)
  "RayQueryGetIntersectionWorldToObjectKHR\0" // IR(51779, 40)
  "AtomicFAddEXT\0" // IR(51819, 14)
  "TypeBufferSurfaceINTEL\0" // IR(51833, 23)
  "TypeStructContinuedINTEL\0" // IR(51856, 25)
  "ConstantCompositeContinuedINTEL\0" // IR(51881, 32)
  "SpecConstantCompositeContinuedINTEL\0" // IR(51913, 36)
  "CompositeConstructContinuedINTEL\0" // IR(51949, 33)
  "ConvertFToBF16INTEL\0" // IR(51982, 20)
  "ConvertBF16ToFINTEL\0" // IR(52002, 20)
  "ControlBarrierArriveEXT\0" // IR(52022, 24)
  "ControlBarrierArriveINTEL\0" // IR(52046, 26)
  "ControlBarrierWaitEXT\0" // IR(52072, 22)
  "ControlBarrierWaitINTEL\0" // IR(52094, 24)
  "TaskSequenceCreateALTERA\0" // IR(52118, 25)
  "TaskSequenceCreateINTEL\0" // IR(52143, 24)
  "TaskSequenceAsyncALTERA\0" // IR(52167, 24)
  "TaskSequenceAsyncINTEL\0" // IR(52191, 23)
  "TaskSequenceGetALTERA\0" // IR(52214, 22)
  "TaskSequenceGetINTEL\0" // IR(52236, 21)
  "TaskSequenceReleaseALTERA\0" // IR(52257, 26)
  "TaskSequenceReleaseINTEL\0" // IR(52283, 25)
  "TypeTaskSequenceALTERA\0" // IR(52308, 23)
  "TypeTaskSequenceINTEL\0" // IR(52331, 22)
  "StochasticRoundFToFINTEL\0" // IR(52353, 25)
  "ClampStochasticRoundFToSINTEL\0" // IR(52378, 30)
  "SubgroupBlockPrefetchINTEL\0" // IR(52408, 27)
  "Subgroup2DBlockLoadINTEL\0" // IR(52435, 25)
  "Subgroup2DBlockLoadTransformINTEL\0" // IR(52460, 34)
  "Subgroup2DBlockLoadTransposeINTEL\0" // IR(52494, 34)
  "Subgroup2DBlockPrefetchINTEL\0" // IR(52528, 29)
  "Subgroup2DBlockStoreINTEL\0" // IR(52557, 26)
  "SPV_OPERAND_TYPE_OPTIONAL_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS\0" // IR(52583, 62)
  "BitwiseFunctionINTEL\0" // IR(52645, 21)
  "ConditionalExtensionINTEL\0" // IR(52666, 26)
  "ConditionalEntryPointINTEL\0" // IR(52692, 27)
  "ConditionalCapabilityINTEL\0" // IR(52719, 27)
  "SpecConstantTargetINTEL\0" // IR(52746, 24)
  "SpecConstantArchitectureINTEL\0" // IR(52770, 30)
  "SPV_OPERAND_TYPE_VARIABLE_CAPABILITY\0" // IR(52800, 37)
  "SpecConstantCapabilitiesINTEL\0" // IR(52837, 30)
  "ConditionalCopyObjectINTEL\0" // IR(52867, 27)
  "PredicatedLoadINTEL\0" // IR(52894, 20)
  "PredicatedStoreINTEL\0" // IR(52914, 21)
  "GroupIMulKHR\0" // IR(52935, 13)
  "GroupFMulKHR\0" // IR(52948, 13)
  "GroupBitwiseAndKHR\0" // IR(52961, 19)
  "GroupBitwiseOrKHR\0" // IR(52980, 18)
  "GroupBitwiseXorKHR\0" // IR(52998, 19)
  "GroupLogicalAndKHR\0" // IR(53017, 19)
  "GroupLogicalOrKHR\0" // IR(53036, 18)
  "GroupLogicalXorKHR\0" // IR(53054, 19)
  "ClampConvertFToSINTEL\0" // IR(53073, 22)
  "RoundFToTF32INTEL\0" // IR(53095, 18)
  "MaskedGatherINTEL\0" // IR(53113, 18)
  "MaskedScatterINTEL\0" // IR(53131, 19)
  "ConvertHandleToImageINTEL\0" // IR(53150, 26)
  "ConvertHandleToSamplerINTEL\0" // IR(53176, 28)
  "ConvertHandleToSampledImageINTEL\0" // IR(53204, 33)
  "FDot2MixAcc32VALVE\0" // IR(53237, 19)
  "FDot2MixAcc16VALVE\0" // IR(53256, 19)
  "FDot4MixAcc32VALVE\0" // IR(53275, 19)
  "CALL\0" // IR(53294, 5)
  "MIN_SAD\0" // IR(53299, 8)
  "MIN_SAD_COST\0" // IR(53307, 13)
  "RAW_SAD\0" // IR(53320, 8)
  "DebugInfoNone\0" // IR(53328, 14)
  "DebugCompilationUnit\0" // IR(53342, 21)
  "SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING\0" // IR(53363, 52)
  "DebugTypeBasic\0" // IR(53415, 15)
  "SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS\0" // IR(53430, 34)
  "DebugTypePointer\0" // IR(53464, 17)
  "SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER\0" // IR(53481, 38)
  "DebugTypeQualifier\0" // IR(53519, 19)
  "DebugTypeArray\0" // IR(53538, 15)
  "DebugTypeVector\0" // IR(53553, 16)
  "DebugTypedef\0" // IR(53569, 13)
  "DebugTypeFunction\0" // IR(53582, 18)
  "DebugTypeEnum\0" // IR(53600, 14)
  "SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE\0" // IR(53614, 38)
  "DebugTypeComposite\0" // IR(53652, 19)
  "DebugTypeMember\0" // IR(53671, 16)
  "DebugTypeInheritance\0" // IR(53687, 21)
  "DebugTypePtrToMember\0" // IR(53708, 21)
  "DebugTypeTemplate\0" // IR(53729, 18)
  "DebugTypeTemplateParameter\0" // IR(53747, 27)
  "DebugTypeTemplateTemplateParameter\0" // IR(53774, 35)
  "DebugTypeTemplateParameterPack\0" // IR(53809, 31)
  "DebugGlobalVariable\0" // IR(53840, 20)
  "DebugFunctionDeclaration\0" // IR(53860, 25)
  "DebugFunction\0" // IR(53885, 14)
  "DebugLexicalBlock\0" // IR(53899, 18)
  "DebugLexicalBlockDiscriminator\0" // IR(53917, 31)
  "DebugScope\0" // IR(53948, 11)
  "DebugNoScope\0" // IR(53959, 13)
  "DebugInlinedAt\0" // IR(53972, 15)
  "SPV_OPERAND_TYPE_OPTIONAL_LITERAL_INTEGER\0" // IR(53987, 42)
  "DebugLocalVariable\0" // IR(54029, 19)
  "DebugInlinedVariable\0" // IR(54048, 21)
  "DebugDeclare\0" // IR(54069, 13)
  "DebugValue\0" // IR(54082, 11)
  "SPV_OPERAND_TYPE_DEBUG_OPERATION\0" // IR(54093, 33)
  "DebugOperation\0" // IR(54126, 15)
  "DebugExpression\0" // IR(54141, 16)
  "DebugMacroDef\0" // IR(54157, 14)
  "DebugMacroUndef\0" // IR(54171, 16)
  "Round\0" // IR(54187, 6)
  "RoundEven\0" // IR(54193, 10)
  "Trunc\0" // IR(54203, 6)
  "FAbs\0" // IR(54209, 5)
  "SAbs\0" // IR(54214, 5)
  "FSign\0" // IR(54219, 6)
  "SSign\0" // IR(54225, 6)
  "Floor\0" // IR(54231, 6)
  "Ceil\0" // IR(54237, 5)
  "Fract\0" // IR(54242, 6)
  "Radians\0" // IR(54248, 8)
  "Degrees\0" // IR(54256, 8)
  "Sin\0" // IR(54264, 4)
  "Cos\0" // IR(54268, 4)
  "Tan\0" // IR(54272, 4)
  "Asin\0" // IR(54276, 5)
  "Acos\0" // IR(54281, 5)
  "Atan\0" // IR(54286, 5)
  "Sinh\0" // IR(54291, 5)
  "Cosh\0" // IR(54296, 5)
  "Tanh\0" // IR(54301, 5)
  "Asinh\0" // IR(54306, 6)
  "Acosh\0" // IR(54312, 6)
  "Atanh\0" // IR(54318, 6)
  "Atan2\0" // IR(54324, 6)
  "Pow\0" // IR(54330, 4)
  "Exp\0" // IR(54334, 4)
  "Log\0" // IR(54338, 4)
  "Exp2\0" // IR(54342, 5)
  "Log2\0" // IR(54347, 5)
  "Sqrt\0" // IR(54352, 5)
  "InverseSqrt\0" // IR(54357, 12)
  "Determinant\0" // IR(54369, 12)
  "MatrixInverse\0" // IR(54381, 14)
  "Modf\0" // IR(54395, 5)
  "ModfStruct\0" // IR(54400, 11)
  "FMin\0" // IR(54411, 5)
  "UMin\0" // IR(54416, 5)
  "SMin\0" // IR(54421, 5)
  "FMax\0" // IR(54426, 5)
  "UMax\0" // IR(54431, 5)
  "SMax\0" // IR(54436, 5)
  "FClamp\0" // IR(54441, 7)
  "UClamp\0" // IR(54448, 7)
  "SClamp\0" // IR(54455, 7)
  "FMix\0" // IR(54462, 5)
  "IMix\0" // IR(54467, 5)
  "Step\0" // IR(54472, 5)
  "SmoothStep\0" // IR(54477, 11)
  "Fma\0" // IR(54488, 4)
  "Frexp\0" // IR(54492, 6)
  "FrexpStruct\0" // IR(54498, 12)
  "Ldexp\0" // IR(54510, 6)
  "PackSnorm4x8\0" // IR(54516, 13)
  "PackUnorm4x8\0" // IR(54529, 13)
  "PackSnorm2x16\0" // IR(54542, 14)
  "PackUnorm2x16\0" // IR(54556, 14)
  "PackHalf2x16\0" // IR(54570, 13)
  "PackDouble2x32\0" // IR(54583, 15)
  "UnpackSnorm2x16\0" // IR(54598, 16)
  "UnpackUnorm2x16\0" // IR(54614, 16)
  "UnpackHalf2x16\0" // IR(54630, 15)
  "UnpackSnorm4x8\0" // IR(54645, 15)
  "UnpackUnorm4x8\0" // IR(54660, 15)
  "UnpackDouble2x32\0" // IR(54675, 17)
  "Length\0" // IR(54692, 7)
  "Distance\0" // IR(54699, 9)
  "Cross\0" // IR(54708, 6)
  "Normalize\0" // IR(54714, 10)
  "FaceForward\0" // IR(54724, 12)
  "Reflect\0" // IR(54736, 8)
  "Refract\0" // IR(54744, 8)
  "FindILsb\0" // IR(54752, 9)
  "FindSMsb\0" // IR(54761, 9)
  "FindUMsb\0" // IR(54770, 9)
  "InterpolateAtCentroid\0" // IR(54779, 22)
  "InterpolateAtSample\0" // IR(54801, 20)
  "InterpolateAtOffset\0" // IR(54821, 20)
  "NMin\0" // IR(54841, 5)
  "NMax\0" // IR(54846, 5)
  "NClamp\0" // IR(54851, 7)
  "ArgumentInfo\0" // IR(54858, 13)
  "ArgumentStorageBuffer\0" // IR(54871, 22)
  "ArgumentUniform\0" // IR(54893, 16)
  "ArgumentPodStorageBuffer\0" // IR(54909, 25)
  "ArgumentPodUniform\0" // IR(54934, 19)
  "ArgumentPodPushConstant\0" // IR(54953, 24)
  "ArgumentSampledImage\0" // IR(54977, 21)
  "ArgumentStorageImage\0" // IR(54998, 21)
  "ArgumentSampler\0" // IR(55019, 16)
  "ArgumentWorkgroup\0" // IR(55035, 18)
  "SpecConstantWorkgroupSize\0" // IR(55053, 26)
  "SpecConstantGlobalOffset\0" // IR(55079, 25)
  "SpecConstantWorkDim\0" // IR(55104, 20)
  "PushConstantGlobalOffset\0" // IR(55124, 25)
  "PushConstantEnqueuedLocalSize\0" // IR(55149, 30)
  "PushConstantGlobalSize\0" // IR(55179, 23)
  "PushConstantRegionOffset\0" // IR(55202, 25)
  "PushConstantNumWorkgroups\0" // IR(55227, 26)
  "PushConstantRegionGroupOffset\0" // IR(55253, 30)
  "ConstantDataStorageBuffer\0" // IR(55283, 26)
  "ConstantDataUniform\0" // IR(55309, 20)
  "PropertyRequiredWorkgroupSize\0" // IR(55329, 30)
  "SpecConstantSubgroupMaxSize\0" // IR(55359, 28)
  "ArgumentPointerPushConstant\0" // IR(55387, 28)
  "ArgumentPointerUniform\0" // IR(55415, 23)
  "ProgramScopeVariablesStorageBuffer\0" // IR(55438, 35)
  "ProgramScopeVariablePointerRelocation\0" // IR(55473, 38)
  "ImageArgumentInfoChannelOrderPushConstant\0" // IR(55511, 42)
  "ImageArgumentInfoChannelDataTypePushConstant\0" // IR(55553, 45)
  "ImageArgumentInfoChannelOrderUniform\0" // IR(55598, 37)
  "ImageArgumentInfoChannelDataTypeUniform\0" // IR(55635, 40)
  "ArgumentStorageTexelBuffer\0" // IR(55675, 27)
  "ArgumentUniformTexelBuffer\0" // IR(55702, 27)
  "ConstantDataPointerPushConstant\0" // IR(55729, 32)
  "ProgramScopeVariablePointerPushConstant\0" // IR(55761, 40)
  "PrintfInfo\0" // IR(55801, 11)
  "PrintfBufferStorageBuffer\0" // IR(55812, 26)
  "PrintfBufferPointerPushConstant\0" // IR(55838, 32)
  "NormalizedSamplerMaskPushConstant\0" // IR(55870, 34)
  "WorkgroupVariableSize\0" // IR(55904, 22)
  "DebugPrintf\0" // IR(55926, 12)
  "DebugGraph\0" // IR(55938, 11)
  "DebugTensor\0" // IR(55949, 12)
  "DebugImportedEntity\0" // IR(55961, 20)
  "DebugSource\0" // IR(55981, 12)
  "DebugFunctionDefinition\0" // IR(55993, 24)
  "DebugSourceContinued\0" // IR(56017, 21)
  "DebugLine\0" // IR(56038, 10)
  "DebugNoLine\0" // IR(56048, 12)
  "DebugBuildIdentifier\0" // IR(56060, 21)
  "DebugStoragePath\0" // IR(56081, 17)
  "DebugEntryPoint\0" // IR(56098, 16)
  "DebugTypeMatrix\0" // IR(56114, 16)
  "DebugTypeVectorIdEXT\0" // IR(56130, 21)
  "DebugTypeCooperativeMatrixKHR\0" // IR(56151, 30)
  "Configuration\0" // IR(56181, 14)
  "StartCounter\0" // IR(56195, 13)
  "StopCounter\0" // IR(56208, 12)
  "PushConstants\0" // IR(56220, 14)
  "SpecializationMapEntry\0" // IR(56234, 23)
  "DescriptorSetBuffer\0" // IR(56257, 20)
  "DescriptorSetImage\0" // IR(56277, 19)
  "DescriptorSetSampler\0" // IR(56296, 21)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING\0" // IR(56317, 63)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS\0" // IR(56380, 45)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER\0" // IR(56425, 49)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE\0" // IR(56474, 49)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION\0" // IR(56523, 44)
  "SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY\0" // IR(56567, 50)
  "DebugModuleINTEL\0" // IR(56617, 17)
  "acos\0" // IR(56634, 5)
  "acosh\0" // IR(56639, 6)
  "acospi\0" // IR(56645, 7)
  "asin\0" // IR(56652, 5)
  "asinh\0" // IR(56657, 6)
  "asinpi\0" // IR(56663, 7)
  "atan\0" // IR(56670, 5)
  "atan2\0" // IR(56675, 6)
  "atanh\0" // IR(56681, 6)
  "atanpi\0" // IR(56687, 7)
  "atan2pi\0" // IR(56694, 8)
  "cbrt\0" // IR(56702, 5)
  "ceil\0" // IR(56707, 5)
  "copysign\0" // IR(56712, 9)
  "cos\0" // IR(56721, 4)
  "cosh\0" // IR(56725, 5)
  "cospi\0" // IR(56730, 6)
  "erfc\0" // IR(56736, 5)
  "erf\0" // IR(56741, 4)
  "exp\0" // IR(56745, 4)
  "exp2\0" // IR(56749, 5)
  "exp10\0" // IR(56754, 6)
  "expm1\0" // IR(56760, 6)
  "fabs\0" // IR(56766, 5)
  "fdim\0" // IR(56771, 5)
  "floor\0" // IR(56776, 6)
  "fma\0" // IR(56782, 4)
  "fmax\0" // IR(56786, 5)
  "fmin\0" // IR(56791, 5)
  "fmod\0" // IR(56796, 5)
  "fract\0" // IR(56801, 6)
  "frexp\0" // IR(56807, 6)
  "hypot\0" // IR(56813, 6)
  "ilogb\0" // IR(56819, 6)
  "ldexp\0" // IR(56825, 6)
  "lgamma\0" // IR(56831, 7)
  "lgamma_r\0" // IR(56838, 9)
  "log\0" // IR(56847, 4)
  "log2\0" // IR(56851, 5)
  "log10\0" // IR(56856, 6)
  "log1p\0" // IR(56862, 6)
  "logb\0" // IR(56868, 5)
  "mad\0" // IR(56873, 4)
  "maxmag\0" // IR(56877, 7)
  "minmag\0" // IR(56884, 7)
  "modf\0" // IR(56891, 5)
  "nan\0" // IR(56896, 4)
  "nextafter\0" // IR(56900, 10)
  "pow\0" // IR(56910, 4)
  "pown\0" // IR(56914, 5)
  "powr\0" // IR(56919, 5)
  "remainder\0" // IR(56924, 10)
  "remquo\0" // IR(56934, 7)
  "rint\0" // IR(56941, 5)
  "rootn\0" // IR(56946, 6)
  "round\0" // IR(56952, 6)
  "rsqrt\0" // IR(56958, 6)
  "sin\0" // IR(56964, 4)
  "sincos\0" // IR(56968, 7)
  "sinh\0" // IR(56975, 5)
  "sinpi\0" // IR(56980, 6)
  "sqrt\0" // IR(56986, 5)
  "tan\0" // IR(56991, 4)
  "tanh\0" // IR(56995, 5)
  "tanpi\0" // IR(57000, 6)
  "tgamma\0" // IR(57006, 7)
  "trunc\0" // IR(57013, 6)
  "half_cos\0" // IR(57019, 9)
  "half_divide\0" // IR(57028, 12)
  "half_exp\0" // IR(57040, 9)
  "half_exp2\0" // IR(57049, 10)
  "half_exp10\0" // IR(57059, 11)
  "half_log\0" // IR(57070, 9)
  "half_log2\0" // IR(57079, 10)
  "half_log10\0" // IR(57089, 11)
  "half_powr\0" // IR(57100, 10)
  "half_recip\0" // IR(57110, 11)
  "half_rsqrt\0" // IR(57121, 11)
  "half_sin\0" // IR(57132, 9)
  "half_sqrt\0" // IR(57141, 10)
  "half_tan\0" // IR(57151, 9)
  "native_cos\0" // IR(57160, 11)
  "native_divide\0" // IR(57171, 14)
  "native_exp\0" // IR(57185, 11)
  "native_exp2\0" // IR(57196, 12)
  "native_exp10\0" // IR(57208, 13)
  "native_log\0" // IR(57221, 11)
  "native_log2\0" // IR(57232, 12)
  "native_log10\0" // IR(57244, 13)
  "native_powr\0" // IR(57257, 12)
  "native_recip\0" // IR(57269, 13)
  "native_rsqrt\0" // IR(57282, 13)
  "native_sin\0" // IR(57295, 11)
  "native_sqrt\0" // IR(57306, 12)
  "native_tan\0" // IR(57318, 11)
  "fclamp\0" // IR(57329, 7)
  "degrees\0" // IR(57336, 8)
  "fmax_common\0" // IR(57344, 12)
  "fmin_common\0" // IR(57356, 12)
  "mix\0" // IR(57368, 4)
  "radians\0" // IR(57372, 8)
  "step\0" // IR(57380, 5)
  "smoothstep\0" // IR(57385, 11)
  "sign\0" // IR(57396, 5)
  "cross\0" // IR(57401, 6)
  "distance\0" // IR(57407, 9)
  "length\0" // IR(57416, 7)
  "normalize\0" // IR(57423, 10)
  "fast_distance\0" // IR(57433, 14)
  "fast_length\0" // IR(57447, 12)
  "fast_normalize\0" // IR(57459, 15)
  "s_abs\0" // IR(57474, 6)
  "s_abs_diff\0" // IR(57480, 11)
  "s_add_sat\0" // IR(57491, 10)
  "u_add_sat\0" // IR(57501, 10)
  "s_hadd\0" // IR(57511, 7)
  "u_hadd\0" // IR(57518, 7)
  "s_rhadd\0" // IR(57525, 8)
  "u_rhadd\0" // IR(57533, 8)
  "s_clamp\0" // IR(57541, 8)
  "u_clamp\0" // IR(57549, 8)
  "clz\0" // IR(57557, 4)
  "ctz\0" // IR(57561, 4)
  "s_mad_hi\0" // IR(57565, 9)
  "u_mad_sat\0" // IR(57574, 10)
  "s_mad_sat\0" // IR(57584, 10)
  "s_max\0" // IR(57594, 6)
  "u_max\0" // IR(57600, 6)
  "s_min\0" // IR(57606, 6)
  "u_min\0" // IR(57612, 6)
  "s_mul_hi\0" // IR(57618, 9)
  "rotate\0" // IR(57627, 7)
  "s_sub_sat\0" // IR(57634, 10)
  "u_sub_sat\0" // IR(57644, 10)
  "u_upsample\0" // IR(57654, 11)
  "s_upsample\0" // IR(57665, 11)
  "popcount\0" // IR(57676, 9)
  "s_mad24\0" // IR(57685, 8)
  "u_mad24\0" // IR(57693, 8)
  "s_mul24\0" // IR(57701, 8)
  "u_mul24\0" // IR(57709, 8)
  "vloadn\0" // IR(57717, 7)
  "vstoren\0" // IR(57724, 8)
  "vload_half\0" // IR(57732, 11)
  "vload_halfn\0" // IR(57743, 12)
  "vstore_half\0" // IR(57755, 12)
  "vstore_half_r\0" // IR(57767, 14)
  "vstore_halfn\0" // IR(57781, 13)
  "vstore_halfn_r\0" // IR(57794, 15)
  "vloada_halfn\0" // IR(57809, 13)
  "vstorea_halfn\0" // IR(57822, 14)
  "vstorea_halfn_r\0" // IR(57836, 16)
  "shuffle\0" // IR(57852, 8)
  "shuffle2\0" // IR(57860, 9)
  "printf\0" // IR(57869, 7)
  "prefetch\0" // IR(57876, 9)
  "bitselect\0" // IR(57885, 10)
  "select\0" // IR(57895, 7)
  "u_abs\0" // IR(57902, 6)
  "u_abs_diff\0" // IR(57908, 11)
  "u_mul_hi\0" // IR(57919, 9)
  "u_mad_hi\0" // IR(57928, 9)
  "CubeFaceIndexAMD\0" // IR(57937, 17)
  "CubeFaceCoordAMD\0" // IR(57954, 17)
  "TimeAMD\0" // IR(57971, 8)
  "SwizzleInvocationsAMD\0" // IR(57979, 22)
  "SwizzleInvocationsMaskedAMD\0" // IR(58001, 28)
  "WriteInvocationAMD\0" // IR(58029, 19)
  "MbcntAMD\0" // IR(58048, 9)
  "InterpolateAtVertexAMD\0" // IR(58057, 23)
  "FMin3AMD\0" // IR(58080, 9)
  "UMin3AMD\0" // IR(58089, 9)
  "SMin3AMD\0" // IR(58098, 9)
  "FMax3AMD\0" // IR(58107, 9)
  "UMax3AMD\0" // IR(58116, 9)
  "SMax3AMD\0" // IR(58125, 9)
  "FMid3AMD\0" // IR(58134, 9)
  "UMid3AMD\0" // IR(58143, 9)
  "SMid3AMD\0" // IR(58152, 9)
  "ARGMAX\0" // IR(58161, 7)
  "AVG_POOL2D\0" // IR(58168, 11)
  "CONV2D\0" // IR(58179, 7)
  "CONV3D\0" // IR(58186, 7)
  "DEPTHWISE_CONV2D\0" // IR(58193, 17)
  "FFT2D\0" // IR(58210, 6)
  "MATMUL\0" // IR(58216, 7)
  "MAX_POOL2D\0" // IR(58223, 11)
  "RFFT2D\0" // IR(58234, 7)
  "TRANSPOSE_CONV2D\0" // IR(58241, 17)
  "CLAMP\0" // IR(58258, 6)
  "ERF\0" // IR(58264, 4)
  "SIGMOID\0" // IR(58268, 8)
  "TANH\0" // IR(58276, 5)
  "ADD\0" // IR(58281, 4)
  "ARITHMETIC_RIGHT_SHIFT\0" // IR(58285, 23)
  "BITWISE_AND\0" // IR(58308, 12)
  "BITWISE_OR\0" // IR(58320, 11)
  "BITWISE_XOR\0" // IR(58331, 12)
  "INTDIV\0" // IR(58343, 7)
  "LOGICAL_AND\0" // IR(58350, 12)
  "LOGICAL_LEFT_SHIFT\0" // IR(58362, 19)
  "LOGICAL_RIGHT_SHIFT\0" // IR(58381, 20)
  "LOGICAL_OR\0" // IR(58401, 11)
  "LOGICAL_XOR\0" // IR(58412, 12)
  "MAXIMUM\0" // IR(58424, 8)
  "MINIMUM\0" // IR(58432, 8)
  "MUL\0" // IR(58440, 4)
  "POW\0" // IR(58444, 4)
  "SUB\0" // IR(58448, 4)
  "TABLE\0" // IR(58452, 6)
  "ABS\0" // IR(58458, 4)
  "BITWISE_NOT\0" // IR(58462, 12)
  "CEIL\0" // IR(58474, 5)
  "CLZ\0" // IR(58479, 4)
  "COS\0" // IR(58483, 4)
  "EXP\0" // IR(58487, 4)
  "FLOOR\0" // IR(58491, 6)
  "LOG\0" // IR(58497, 4)
  "LOGICAL_NOT\0" // IR(58501, 12)
  "NEGATE\0" // IR(58513, 7)
  "RECIPROCAL\0" // IR(58520, 11)
  "RSQRT\0" // IR(58531, 6)
  "SIN\0" // IR(58537, 4)
  "SELECT\0" // IR(58541, 7)
  "EQUAL\0" // IR(58548, 6)
  "GREATER\0" // IR(58554, 8)
  "GREATER_EQUAL\0" // IR(58562, 14)
  "REDUCE_ALL\0" // IR(58576, 11)
  "REDUCE_ANY\0" // IR(58587, 11)
  "REDUCE_MAX\0" // IR(58598, 11)
  "REDUCE_MIN\0" // IR(58609, 11)
  "REDUCE_PRODUCT\0" // IR(58620, 15)
  "REDUCE_SUM\0" // IR(58635, 11)
  "CONCAT\0" // IR(58646, 7)
  "PAD\0" // IR(58653, 4)
  "RESHAPE\0" // IR(58657, 8)
  "REVERSE\0" // IR(58665, 8)
  "SLICE\0" // IR(58673, 6)
  "TILE\0" // IR(58679, 5)
  "TRANSPOSE\0" // IR(58684, 10)
  "GATHER\0" // IR(58694, 7)
  "SCATTER\0" // IR(58701, 8)
  "RESIZE\0" // IR(58709, 7)
  "CAST\0" // IR(58716, 5)
  "RESCALE\0" // IR(58721, 8)
;

// Array of IndexRanges, where each represents a string by referencing
// the kStrings table.
// This array contains all sequences of alias strings used in the grammar.
// This table is referenced by an IndexRange elsewhere, i.e. by the 'aliases'
// field of an instruction or operand description.
static const IndexRange kAliasSpans[] = {
  IR(6203, 27), // 0 PhysicalStorageBuffer64EXT
  IR(7114, 18), // 1 SubgroupEqMaskKHR
  IR(7169, 18), // 2 SubgroupGeMaskKHR
  IR(7202, 18), // 3 SubgroupGtMaskKHR
  IR(7235, 18), // 4 SubgroupLeMaskKHR
  IR(7268, 18), // 5 SubgroupLtMaskKHR
  IR(8242, 12), // 6 BaryCoordNV
  IR(8297, 19), // 7 BaryCoordNoPerspNV
  IR(8328, 15), // 8 FragmentSizeNV
  IR(8385, 22), // 9 InvocationsPerPixelNV
  IR(8513, 11), // 10 LaunchIdNV
  IR(8538, 13), // 11 LaunchSizeNV
  IR(8569, 17), // 12 WorldRayOriginNV
  IR(8607, 20), // 13 WorldRayDirectionNV
  IR(8646, 18), // 14 ObjectRayOriginNV
  IR(8686, 21), // 15 ObjectRayDirectionNV
  IR(8718, 10), // 16 RayTminNV
  IR(8739, 10), // 17 RayTmaxNV
  IR(8772, 22), // 18 InstanceCustomIndexNV
  IR(8811, 16), // 19 ObjectToWorldNV
  IR(8844, 16), // 20 WorldToObjectNV
  IR(8878, 10), // 21 HitKindNV
  IR(9109, 19), // 22 IncomingRayFlagsNV
  IR(9548, 24), // 23 DeviceBarrierValidINTEL
  IR(11031, 28), // 24 StorageUniformBufferBlock16
  IR(11094, 17), // 25 StorageUniform16
  IR(12119, 27), // 26 ShaderViewportIndexLayerNV
  IR(12163, 22), // 27 FragmentBarycentricNV
  IR(12216, 30), // 28 ComputeDerivativeGroupQuadsNV
  IR(12246, 14), // 29 ShadingRateNV
  IR(12290, 29), // 30 GroupNonUniformPartitionedNV
  IR(12336, 20), // 31 ShaderNonUniformEXT
  IR(12379, 26), // 32 RuntimeDescriptorArrayEXT
  IR(12441, 39), // 33 InputAttachmentArrayDynamicIndexingEXT
  IR(12519, 42), // 34 UniformTexelBufferArrayDynamicIndexingEXT
  IR(12600, 42), // 35 StorageTexelBufferArrayDynamicIndexingEXT
  IR(12679, 40), // 36 UniformBufferArrayNonUniformIndexingEXT
  IR(12755, 39), // 37 SampledImageArrayNonUniformIndexingEXT
  IR(12831, 40), // 38 StorageBufferArrayNonUniformIndexingEXT
  IR(12907, 39), // 39 StorageImageArrayNonUniformIndexingEXT
  IR(12985, 42), // 40 InputAttachmentArrayNonUniformIndexingEXT
  IR(13069, 45), // 41 UniformTexelBufferArrayNonUniformIndexingEXT
  IR(13156, 45), // 42 StorageTexelBufferArrayNonUniformIndexingEXT
  IR(13219, 21), // 43 VulkanMemoryModelKHR
  IR(13269, 32), // 44 VulkanMemoryModelDeviceScopeKHR
  IR(13301, 34), // 45 PhysicalStorageBufferAddressesEXT
  IR(13367, 31), // 46 ComputeDerivativeGroupLinearNV
  IR(13571, 28), // 47 DemoteToHelperInvocationEXT
  IR(13651, 29), // 48 RayTracingOpacityMicromapEXT
  IR(13956, 30), // 49 CooperativeMatrixReductionsNV
  IR(14058, 40), // 50 CooperativeMatrixPerElementOperationsNV
  IR(14811, 26), // 51 FPGAMemoryAttributesINTEL
  IR(14890, 32), // 52 ArbitraryPrecisionIntegersINTEL
  IR(14960, 37), // 53 ArbitraryPrecisionFloatingPointINTEL
  IR(15050, 22), // 54 FPGALoopControlsINTEL
  IR(15145, 24), // 55 FPGAMemoryAccessesINTEL
  IR(15197, 27), // 56 FPGAClusterAttributesINTEL
  IR(15239, 14), // 57 LoopFuseINTEL
  IR(15274, 20), // 58 FPGADSPControlINTEL
  IR(15361, 40), // 59 FPGAInvocationPipeliningAttributesINTEL
  IR(15426, 24), // 60 FPGABufferLocationINTEL
  IR(15485, 34), // 61 ArbitraryPrecisionFixedPointINTEL
  IR(15543, 23), // 62 USMStorageClassesINTEL
  IR(15596, 29), // 63 RuntimeAlignedAttributeINTEL
  IR(15639, 13), // 64 IOPipesINTEL
  IR(15672, 19), // 65 BlockingPipesINTEL
  IR(15705, 13), // 66 FPGARegINTEL
  IR(15737, 22), // 67 DotProductInputAllKHR
  IR(15781, 25), // 68 DotProductInput4x8BitKHR
  IR(15834, 31), // 69 DotProductInput4x8BitPackedKHR
  IR(15876, 14), // 70 DotProductKHR
  IR(16090, 13), // 71 OptNoneINTEL
  IR(16184, 18), // 72 SplitBarrierINTEL
  IR(16251, 29), // 73 FPGAClusterAttributesV2INTEL
  IR(16327, 18), // 74 TaskSequenceINTEL
  IR(16386, 24), // 75 FPGALatencyControlINTEL
  IR(16439, 28), // 76 FPGAArgumentInterfacesINTEL
  IR(16533, 35), // 77 GlobalVariableFPGADecorationsINTEL
  IR(19783, 15), // 78 PerPrimitiveNV
  IR(19831, 12), // 79 PerVertexNV
  IR(19854, 14), // 80 NonUniformEXT
  IR(19884, 19), // 81 RestrictPointerEXT
  IR(19918, 18), // 82 AliasedPointerEXT
  IR(20311, 24), // 83 HlslCounterBufferGOOGLE
  IR(20348, 19), // 84 HlslSemanticGOOGLE
  IR(20478, 14), // 85 RegisterINTEL
  IR(20505, 12), // 86 MemoryINTEL
  IR(20532, 14), // 87 NumbanksINTEL
  IR(20562, 15), // 88 BankwidthINTEL
  IR(20600, 22), // 89 MaxPrivateCopiesINTEL
  IR(20639, 16), // 90 SinglepumpINTEL
  IR(20672, 16), // 91 DoublepumpINTEL
  IR(20708, 19), // 92 MaxReplicatesINTEL
  IR(20748, 20), // 93 SimpleDualPortINTEL
  IR(20780, 11), // 94 MergeINTEL
  IR(20848, 14), // 95 BankBitsINTEL
  IR(20883, 20), // 96 ForcePow2DepthINTEL
  IR(20920, 16), // 97 StridesizeINTEL
  IR(20951, 14), // 98 WordsizeINTEL
  IR(20984, 18), // 99 TrueDualPortINTEL
  IR(21022, 19), // 100 BurstCoalesceINTEL
  IR(21057, 15), // 101 CacheSizeINTEL
  IR(21101, 28), // 102 DontStaticallyCoalesceINTEL
  IR(21144, 14), // 103 PrefetchINTEL
  IR(21176, 17), // 104 StallEnableINTEL
  IR(21219, 25), // 105 FuseLoopsInFunctionINTEL
  IR(21264, 19), // 106 MathOpDSPModeINTEL
  IR(21337, 24), // 107 InitiationIntervalINTEL
  IR(21382, 20), // 108 MaxConcurrencyINTEL
  IR(21423, 20), // 109 PipelineEnableINTEL
  IR(21464, 20), // 110 BufferLocationINTEL
  IR(21504, 19), // 111 IOPipeStorageINTEL
  IR(21682, 15), // 112 StallFreeINTEL
  IR(21780, 25), // 113 LatencyControlLabelINTEL
  IR(21836, 30), // 114 LatencyControlConstraintINTEL
  IR(21894, 27), // 115 ConduitKernelArgumentINTEL
  IR(21953, 31), // 116 RegisterMapKernelArgumentINTEL
  IR(22018, 33), // 117 MMHostInterfaceAddressWidthINTEL
  IR(22082, 30), // 118 MMHostInterfaceDataWidthINTEL
  IR(22141, 28), // 119 MMHostInterfaceLatencyINTEL
  IR(22238, 34), // 120 MMHostInterfaceReadWriteModeINTEL
  IR(22302, 29), // 121 MMHostInterfaceMaxBurstINTEL
  IR(22364, 32), // 122 MMHostInterfaceWaitRequestINTEL
  IR(22423, 26), // 123 StableKernelArgumentINTEL
  IR(22566, 14), // 124 InitModeINTEL
  IR(22609, 28), // 125 ImplementInRegisterMapINTEL
  IR(24005, 14), // 126 OutputLinesNV
  IR(24039, 19), // 127 OutputPrimitivesNV
  IR(24082, 23), // 128 DerivativeGroupQuadsNV
  IR(24130, 24), // 129 DerivativeGroupLinearNV
  IR(24173, 18), // 130 OutputTrianglesNV
  IR(24942, 16), // 131 RayGenerationNV
  IR(24974, 15), // 132 IntersectionNV
  IR(24999, 9), // 133 AnyHitNV
  IR(25022, 13), // 134 ClosestHitNV
  IR(25043, 7), // 135 MissNV
  IR(25062, 11), // 136 CallableNV
  IR(25249, 23), // 137 AllowContractFastINTEL
  IR(25285, 18), // 138 AllowReassocINTEL
  IR(25511, 20), // 139 RuntimeAlignedINTEL
  IR(25655, 20), // 140 PartitionedReduceNV
  IR(25703, 27), // 141 PartitionedInclusiveScanNV
  IR(25758, 27), // 142 PartitionedExclusiveScanNV
  IR(25889, 22), // 143 MakeTexelAvailableKHR
  IR(25928, 20), // 144 MakeTexelVisibleKHR
  IR(25964, 19), // 145 NonPrivateTexelKHR
  IR(25997, 17), // 146 VolatileTexelKHR
  IR(26556, 27), // 147 InitOnDeviceReprogramINTEL
  IR(26607, 23), // 148 InitOnDeviceResetINTEL
  IR(26949, 21), // 149 DependencyArrayINTEL
  IR(26989, 18), // 150 LoopCoalesceINTEL
  IR(27029, 21), // 151 MaxInterleavingINTEL
  IR(27077, 26), // 152 SpeculatedIterationsINTEL
  IR(27118, 14), // 153 NoFusionINTEL
  IR(27148, 15), // 154 LoopCountINTEL
  IR(27190, 26), // 155 MaxReinvocationDelayINTEL
  IR(27582, 24), // 156 MakePointerAvailableKHR
  IR(27625, 22), // 157 MakePointerVisibleKHR
  IR(27665, 21), // 158 NonPrivatePointerKHR
  IR(27752, 10), // 159 VulkanKHR
  IR(17512, 5), // 160 None
  IR(27935, 16), // 161 OutputMemoryKHR
  IR(27965, 17), // 162 MakeAvailableKHR
  IR(27994, 15), // 163 MakeVisibleKHR
  IR(28070, 28), // 164 PackedVectorFormat4x8BitKHR
  IR(28385, 24), // 165 SkipBuiltinPrimitivesNV
  IR(28452, 30), // 166 ForceOpacityMicromap2StateEXT
  IR(29155, 15), // 167 QueueFamilyKHR
  IR(29540, 15), // 168 CallableDataNV
  IR(29579, 23), // 169 IncomingCallableDataNV
  IR(29616, 13), // 170 RayPayloadNV
  IR(29645, 15), // 171 HitAttributeNV
  IR(29682, 21), // 172 IncomingRayPayloadNV
  IR(29725, 21), // 173 ShaderRecordBufferNV
  IR(29768, 25), // 174 PhysicalStorageBufferEXT
  IR(29894, 16), // 175 DeviceOnlyINTEL
  IR(29925, 14), // 176 HostOnlyINTEL
  IR(37180, 8), // 177 SDotKHR
  IR(37193, 8), // 178 UDotKHR
  IR(37207, 9), // 179 SUDotKHR
  IR(37227, 14), // 180 SDotAccSatKHR
  IR(37252, 14), // 181 UDotAccSatKHR
  IR(37278, 15), // 182 SUDotAccSatKHR
  IR(39946, 24), // 183 TypeCooperativeVectorNV
  IR(40143, 27), // 184 CooperativeMatrixConvertNV
  IR(40233, 27), // 185 GroupNonUniformPartitionNV
  IR(41315, 21), // 186 ReportIntersectionNV
  IR(41490, 28), // 187 TypeAccelerationStructureNV
  IR(41571, 23), // 188 RayQueryGetClusterIdNV
  IR(42032, 26), // 189 CooperativeMatrixReduceNV
  IR(42227, 32), // 190 CooperativeMatrixPerElementOpNV
  IR(43799, 21), // 191 DecorateStringGOOGLE
  IR(43841, 27), // 192 MemberDecorateStringGOOGLE
  IR(49098, 28), // 193 ArbitraryFloatSinCosPiINTEL
  IR(49151, 24), // 194 ArbitraryFloatCastINTEL
  IR(49207, 31), // 195 ArbitraryFloatCastFromIntINTEL
  IR(49268, 29), // 196 ArbitraryFloatCastToIntINTEL
  IR(49321, 23), // 197 ArbitraryFloatAddINTEL
  IR(49368, 23), // 198 ArbitraryFloatSubINTEL
  IR(49415, 23), // 199 ArbitraryFloatMulINTEL
  IR(49462, 23), // 200 ArbitraryFloatDivINTEL
  IR(49508, 22), // 201 ArbitraryFloatGTINTEL
  IR(49553, 22), // 202 ArbitraryFloatGEINTEL
  IR(49598, 22), // 203 ArbitraryFloatLTINTEL
  IR(49643, 22), // 204 ArbitraryFloatLEINTEL
  IR(49688, 22), // 205 ArbitraryFloatEQINTEL
  IR(49736, 25), // 206 ArbitraryFloatRecipINTEL
  IR(49787, 25), // 207 ArbitraryFloatRSqrtINTEL
  IR(49837, 24), // 208 ArbitraryFloatCbrtINTEL
  IR(49887, 25), // 209 ArbitraryFloatHypotINTEL
  IR(49937, 24), // 210 ArbitraryFloatSqrtINTEL
  IR(50621, 15), // 211 FixedSqrtINTEL
  IR(50653, 16), // 212 FixedRecipINTEL
  IR(50686, 16), // 213 FixedRsqrtINTEL
  IR(50717, 14), // 214 FixedSinINTEL
  IR(50746, 14), // 215 FixedCosINTEL
  IR(50778, 17), // 216 FixedSinCosINTEL
  IR(50812, 16), // 217 FixedSinPiINTEL
  IR(50845, 16), // 218 FixedCosPiINTEL
  IR(50881, 19), // 219 FixedSinCosPiINTEL
  IR(50915, 14), // 220 FixedLogINTEL
  IR(50944, 14), // 221 FixedExpINTEL
  IR(50988, 29), // 222 PtrCastToCrossWorkgroupINTEL
  IR(51047, 29), // 223 CrossWorkgroupCastToPtrINTEL
  IR(51099, 22), // 224 ReadPipeBlockingINTEL
  IR(51145, 23), // 225 WritePipeBlockingINTEL
  IR(52046, 26), // 226 ControlBarrierArriveINTEL
  IR(52094, 24), // 227 ControlBarrierWaitINTEL
  IR(52143, 24), // 228 TaskSequenceCreateINTEL
  IR(52191, 23), // 229 TaskSequenceAsyncINTEL
  IR(52236, 21), // 230 TaskSequenceGetINTEL
  IR(52283, 25), // 231 TaskSequenceReleaseINTEL
  IR(52331, 22), // 232 TypeTaskSequenceINTEL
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
  spv::Capability::VectorAnyINTEL, // 111
  spv::Capability::Int8, // 112
  spv::Capability::FPGAClusterAttributesALTERA, // 113
  spv::Capability::FPGAKernelAttributesINTEL, // 114
  spv::Capability::Subgroup2DBlockIOINTEL, // 115
  spv::Capability::VariableLengthArrayINTEL, // 116
  spv::Capability::UntypedPointersKHR, // 117
  spv::Capability::SpecConditionalINTEL, // 118
  spv::Capability::Int16, // 119
  spv::Capability::AtomicInt16CompareExchangeINTEL, // 120
  spv::Capability::Float16, // 121
  spv::Capability::Float8EXT, // 122
  spv::Capability::CooperativeMatrixLayoutsARM, // 123
  spv::Capability::Shader, // 124
  spv::Capability::Kernel, // 125
  spv::Capability::Shader, // 126
  spv::Capability::UniformDecoration, // 127
  spv::Capability::GeometryStreams, // 128
  spv::Capability::TransformFeedback, // 129
  spv::Capability::Kernel, // 130
  spv::Capability::FloatControls2, // 131
  spv::Capability::ConstantDataKHR, // 132
  spv::Capability::SampleMaskOverrideCoverageNV, // 133
  spv::Capability::GeometryShaderPassthroughNV, // 134
  spv::Capability::MeshShadingNV, // 135
  spv::Capability::MeshShadingEXT, // 136
  spv::Capability::PushConstantBanksNV, // 137
  spv::Capability::ShaderInvocationReorderNV, // 138
  spv::Capability::ShaderInvocationReorderEXT, // 139
  spv::Capability::BindlessTextureNV, // 140
  spv::Capability::CooperativeMatrixConversionsEXT, // 141
  spv::Capability::VectorComputeINTEL, // 142
  spv::Capability::IndirectReferencesINTEL, // 143
  spv::Capability::AsmINTEL, // 144
  spv::Capability::FunctionFloatControlINTEL, // 145
  spv::Capability::FPGAMemoryAttributesALTERA, // 146
  spv::Capability::FPGAMemoryAccessesALTERA, // 147
  spv::Capability::LoopFuseALTERA, // 148
  spv::Capability::FPGADSPControlALTERA, // 149
  spv::Capability::MemoryAccessAliasingINTEL, // 150
  spv::Capability::FPGAInvocationPipeliningAttributesALTERA, // 151
  spv::Capability::FPGABufferLocationALTERA, // 152
  spv::Capability::IOPipesALTERA, // 153
  spv::Capability::FPGAClusterAttributesV2ALTERA, // 154
  spv::Capability::FPMaxErrorINTEL, // 155
  spv::Capability::FPGALatencyControlALTERA, // 156
  spv::Capability::FPGAArgumentInterfacesALTERA, // 157
  spv::Capability::GlobalVariableHostAccessINTEL, // 158
  spv::Capability::GlobalVariableFPGADecorationsALTERA, // 159
  spv::Capability::CacheControlsINTEL, // 160
  spv::Capability::IntrinsicSAMSUNG, // 161
  spv::Capability::TileImageColorReadAccessEXT, // 162
  spv::Capability::Geometry, // 163
  spv::Capability::Tessellation, // 164
  spv::Capability::MeshShadingNV, // 165
  spv::Capability::MeshShadingEXT, // 166
  spv::Capability::Geometry, // 167
  spv::Capability::MeshShadingNV, // 168
  spv::Capability::MeshShadingEXT, // 169
  spv::Capability::SubgroupDispatch, // 170
  spv::Capability::TileImageDepthReadAccessEXT, // 171
  spv::Capability::TileImageStencilReadAccessEXT, // 172
  spv::Capability::SampleMaskPostDepthCoverage, // 173
  spv::Capability::DenormPreserve, // 174
  spv::Capability::DenormFlushToZero, // 175
  spv::Capability::SignedZeroInfNanPreserve, // 176
  spv::Capability::RoundingModeRTE, // 177
  spv::Capability::RoundingModeRTZ, // 178
  spv::Capability::SubgroupSizeQCOM, // 179
  spv::Capability::QuadControlKHR, // 180
  spv::Capability::PoisonFreezeKHR, // 181
  spv::Capability::ComputeDerivativeGroupQuadsKHR, // 182
  spv::Capability::ComputeDerivativeGroupLinearKHR, // 183
  spv::Capability::FragmentShaderPixelInterlockEXT, // 184
  spv::Capability::FragmentShaderSampleInterlockEXT, // 185
  spv::Capability::FragmentShaderShadingRateInterlockEXT, // 186
  spv::Capability::Shader64BitIndexingEXT, // 187
  spv::Capability::RoundToInfinityINTEL, // 188
  spv::Capability::KernelAttributesINTEL, // 189
  spv::Capability::FloatControls2, // 190
  spv::Capability::RayTracingOpacityMicromapExecutionModeKHR, // 191
  spv::Capability::FPGAKernelAttributesv2INTEL, // 192
  spv::Capability::RegisterLimitsINTEL, // 193
  spv::Capability::Float6EXT, // 194
  spv::Capability::Float4EXT, // 195
  spv::Capability::Float8UnsignedE8M0EXT, // 196
  spv::Capability::MXInt8EXT, // 197
  spv::Capability::FloatControls2, // 198
  spv::Capability::FPFastMathModeINTEL, // 199
  spv::Capability::OptNoneEXT, // 200
  spv::Capability::RuntimeAlignedAttributeALTERA, // 201
  spv::Capability::Kernel, // 202
  spv::Capability::GroupNonUniformArithmetic, // 203
  spv::Capability::GroupNonUniformBallot, // 204
  spv::Capability::GroupNonUniformClustered, // 205
  spv::Capability::GroupNonUniformPartitionedEXT, // 206
  spv::Capability::ImageGatherExtended, // 207
  spv::Capability::MinLod, // 208
  spv::Capability::VulkanMemoryModel, // 209
  spv::Capability::WeakLinkageAMD, // 210
  spv::Capability::FPGALoopControlsALTERA, // 211
  spv::Capability::ArbitraryPrecisionFixedPointALTERA, // 212
  spv::Capability::RawAccessChainsNV, // 213
  spv::Capability::RayTraversalPrimitiveCullingKHR, // 214
  spv::Capability::RayTracingOpacityMicromapKHR, // 215
  spv::Capability::StorageImageExtendedFormats, // 216
  spv::Capability::Int64ImageEXT, // 217
  spv::Capability::Shader, // 218
  spv::Capability::VectorComputeINTEL, // 219
  spv::Capability::GenericPointer, // 220
  spv::Capability::FunctionPointersINTEL, // 221
  spv::Capability::USMStorageClassesALTERA, // 222
  spv::Capability::CooperativeMatrixTensorAddressingNV, // 223
  spv::Capability::CooperativeMatrixDecodeVectorNV, // 224
  spv::Capability::TensorsARM, // 225
  spv::Capability::Addresses, // 226
  spv::Capability::PhysicalStorageBufferAddresses, // 227
  spv::Capability::LiteralSampler, // 228
  spv::Capability::Addresses, // 229
  spv::Capability::UntypedPointersKHR, // 230
  spv::Capability::Addresses, // 231
  spv::Capability::VariablePointers, // 232
  spv::Capability::VariablePointersStorageBuffer, // 233
  spv::Capability::PhysicalStorageBufferAddresses, // 234
  spv::Capability::Kernel, // 235
  spv::Capability::ImageQuery, // 236
  spv::Capability::ImageQuery, // 237
  spv::Capability::Shader, // 238
  spv::Capability::BitInstructions, // 239
  spv::Capability::DerivativeControl, // 240
  spv::Capability::Groups, // 241
  spv::Capability::SparseResidency, // 242
  spv::Capability::PipeStorage, // 243
  spv::Capability::NamedBarrier, // 244
  spv::Capability::GroupNonUniformVote, // 245
  spv::Capability::GroupNonUniformBallot, // 246
  spv::Capability::GroupNonUniformShuffle, // 247
  spv::Capability::GroupNonUniformShuffleRelative, // 248
  spv::Capability::GroupNonUniformArithmetic, // 249
  spv::Capability::GroupNonUniformClustered, // 250
  spv::Capability::GroupNonUniformPartitionedEXT, // 251
  spv::Capability::GroupNonUniformQuad, // 252
  spv::Capability::Addresses, // 253
  spv::Capability::VariablePointers, // 254
  spv::Capability::VariablePointersStorageBuffer, // 255
  spv::Capability::GraphARM, // 256
  spv::Capability::BitcastExtractEXT, // 257
  spv::Capability::SubgroupBallotKHR, // 258
  spv::Capability::FMAKHR, // 259
  spv::Capability::SubgroupVoteKHR, // 260
  spv::Capability::GroupNonUniformRotateKHR, // 261
  spv::Capability::RayTracingKHR, // 262
  spv::Capability::RayQueryKHR, // 263
  spv::Capability::DotProduct, // 264
  spv::Capability::ReplicatedCompositesEXT, // 265
  spv::Capability::TextureSampleWeightedQCOM, // 266
  spv::Capability::TextureBoxFilterQCOM, // 267
  spv::Capability::TextureBlockMatchQCOM, // 268
  spv::Capability::CooperativeMatrixConversionQCOM, // 269
  spv::Capability::TextureBlockMatch2QCOM, // 270
  spv::Capability::BFloat16MulAddQCOM, // 271
  spv::Capability::ImageGatherLinearQCOM, // 272
  spv::Capability::ImageGatherExtendedModesQCOM, // 273
  spv::Capability::FragmentMaskAMD, // 274
  spv::Capability::ShaderClockKHR, // 275
  spv::Capability::AbortKHR, // 276
  spv::Capability::RayQueryMultiLevelAccelerationStructureAMDX, // 277
  spv::Capability::ImageFootprintNV, // 278
  spv::Capability::CooperativeVectorNV, // 279
  spv::Capability::LongVectorEXT, // 280
  spv::Capability::CooperativeVectorNV, // 281
  spv::Capability::CooperativeVectorTrainingNV, // 282
  spv::Capability::CooperativeMatrixConversionsEXT, // 283
  spv::Capability::CooperativeMatrixConversionsNV, // 284
  spv::Capability::DisplacementMicromapNV, // 285
  spv::Capability::RayQueryPositionFetchKHR, // 286
  spv::Capability::RayTracingNV, // 287
  spv::Capability::RayTracingKHR, // 288
  spv::Capability::RayQueryKHR, // 289
  spv::Capability::DisplacementMicromapNV, // 290
  spv::Capability::CooperativeMatrixNV, // 291
  spv::Capability::CooperativeMatrixGetCoordinateEXT, // 292
  spv::Capability::FragmentShaderSampleInterlockEXT, // 293
  spv::Capability::FragmentShaderPixelInterlockEXT, // 294
  spv::Capability::FragmentShaderShadingRateInterlockEXT, // 295
  spv::Capability::CooperativeMatrixReductionsEXT, // 296
  spv::Capability::CooperativeMatrixPerElementOperationsEXT, // 297
  spv::Capability::TensorAddressingNV, // 298
  spv::Capability::DemoteToHelperInvocation, // 299
  spv::Capability::CooperativeMatrixConversionsNV, // 300
  spv::Capability::SubgroupShuffleINTEL, // 301
  spv::Capability::SubgroupBufferBlockIOINTEL, // 302
  spv::Capability::SubgroupImageBlockIOINTEL, // 303
  spv::Capability::SubgroupImageMediaBlockIOINTEL, // 304
  spv::Capability::IntegerFunctions2INTEL, // 305
  spv::Capability::AtomicFloat16MinMaxEXT, // 306
  spv::Capability::AtomicFloat32MinMaxEXT, // 307
  spv::Capability::AtomicFloat64MinMaxEXT, // 308
  spv::Capability::AtomicFloat16VectorNV, // 309
  spv::Capability::ExpectAssumeKHR, // 310
  spv::Capability::SubgroupAvcMotionEstimationINTEL, // 311
  spv::Capability::SubgroupAvcMotionEstimationINTEL, // 312
  spv::Capability::SubgroupAvcMotionEstimationIntraINTEL, // 313
  spv::Capability::SubgroupAvcMotionEstimationINTEL, // 314
  spv::Capability::SubgroupAvcMotionEstimationChromaINTEL, // 315
  spv::Capability::VariableLengthArrayINTEL, // 316
  spv::Capability::ArbitraryPrecisionFloatingPointALTERA, // 317
  spv::Capability::UnstructuredLoopControlsINTEL, // 318
  spv::Capability::BlockingPipesALTERA, // 319
  spv::Capability::FPGARegALTERA, // 320
  spv::Capability::AtomicFloat16AddEXT, // 321
  spv::Capability::AtomicFloat32AddEXT, // 322
  spv::Capability::AtomicFloat64AddEXT, // 323
  spv::Capability::AtomicFloat16VectorNV, // 324
  spv::Capability::LongCompositesINTEL, // 325
  spv::Capability::BFloat16ConversionINTEL, // 326
  spv::Capability::SplitBarrierEXT, // 327
  spv::Capability::ArithmeticFenceEXT, // 328
  spv::Capability::TaskSequenceALTERA, // 329
  spv::Capability::SubgroupBitcastShuffleINTEL, // 330
  spv::Capability::FloatConversionsFToFINTEL, // 331
  spv::Capability::FloatConversionsFToSINTEL, // 332
  spv::Capability::SubgroupBufferPrefetchINTEL, // 333
  spv::Capability::Subgroup2DBlockTransformINTEL, // 334
  spv::Capability::Subgroup2DBlockTransposeINTEL, // 335
  spv::Capability::SubgroupMatrixMultiplyAccumulateINTEL, // 336
  spv::Capability::TernaryBitwiseFunctionINTEL, // 337
  spv::Capability::UntypedVariableLengthArrayINTEL, // 338
  spv::Capability::FunctionVariantsINTEL, // 339
  spv::Capability::PredicatedIOINTEL, // 340
  spv::Capability::PauseINTEL, // 341
  spv::Capability::GroupUniformArithmeticKHR, // 342
  spv::Capability::TensorFloat32RoundingINTEL, // 343
  spv::Capability::MaskedGatherScatterINTEL, // 344
  spv::Capability::BindlessImagesINTEL, // 345
  spv::Capability::DotProductFloat16AccFloat32VALVE, // 346
  spv::Capability::DotProductBFloat16AccVALVE, // 347
  spv::Capability::DotProductFloat16AccFloat16VALVE, // 348
  spv::Capability::DotProductBFloat16AccVALVE, // 349
  spv::Capability::DotProductFloat8AccFloat32VALVE, // 350
  spv::Capability::Float64, // 351
  spv::Capability::InterpolationFunction, // 352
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
  spvtools::Extension::kSPV_QCOM_multiple_wait_queues, // 59
  spvtools::Extension::kSPV_QCOM_image_processing3, // 60
  spvtools::Extension::kSPV_AMD_gpu_shader_half_float_fetch, // 61
  spvtools::Extension::kSPV_AMD_texture_gather_bias_lod, // 62
  spvtools::Extension::kSPV_AMD_shader_fragment_mask, // 63
  spvtools::Extension::kSPV_AMD_shader_image_load_store_lod, // 64
  spvtools::Extension::kSPV_EXT_shader_image_int64, // 65
  spvtools::Extension::kSPV_KHR_shader_clock, // 66
  spvtools::Extension::kSPV_AMDX_shader_enqueue, // 67
  spvtools::Extension::kSPV_KHR_quad_control, // 68
  spvtools::Extension::kSPV_INTEL_int4, // 69
  spvtools::Extension::kSPV_KHR_bfloat16, // 70
  spvtools::Extension::kSPV_KHR_abort, // 71
  spvtools::Extension::kSPV_EXT_descriptor_heap, // 72
  spvtools::Extension::kSPV_KHR_constant_data, // 73
  spvtools::Extension::kSPV_KHR_poison_freeze, // 74
  spvtools::Extension::kSPV_AMD_weak_linkage, // 75
  spvtools::Extension::kSPV_AMDX_multi_level_acceleration_structure, // 76
  spvtools::Extension::kSPV_NV_sample_mask_override_coverage, // 77
  spvtools::Extension::kSPV_NV_geometry_shader_passthrough, // 78
  spvtools::Extension::kSPV_EXT_shader_viewport_index_layer, // 79
  spvtools::Extension::kSPV_NV_viewport_array2, // 80
  spvtools::Extension::kSPV_NV_viewport_array2, // 81
  spvtools::Extension::kSPV_NVX_multiview_per_view_attributes, // 82
  spvtools::Extension::kSPV_NV_shader_image_footprint, // 83
  spvtools::Extension::kSPV_NV_compute_shader_derivatives, // 84
  spvtools::Extension::kSPV_KHR_compute_shader_derivatives, // 85
  spvtools::Extension::kSPV_NV_shader_subgroup_partitioned, // 86
  spvtools::Extension::kSPV_EXT_shader_subgroup_partitioned, // 87
  spvtools::Extension::kSPV_EXT_descriptor_indexing, // 88
  spvtools::Extension::kSPV_KHR_ray_tracing_position_fetch, // 89
  spvtools::Extension::kSPV_KHR_vulkan_memory_model, // 90
  spvtools::Extension::kSPV_NV_cooperative_matrix, // 91
  spvtools::Extension::kSPV_EXT_fragment_shader_interlock, // 92
  spvtools::Extension::kSPV_EXT_demote_to_helper_invocation, // 93
  spvtools::Extension::kSPV_NV_displacement_micromap, // 94
  spvtools::Extension::kSPV_KHR_opacity_micromap, // 95
  spvtools::Extension::kSPV_EXT_opacity_micromap, // 96
  spvtools::Extension::kSPV_NV_shader_invocation_reorder, // 97
  spvtools::Extension::kSPV_EXT_shader_invocation_reorder, // 98
  spvtools::Extension::kSPV_NV_bindless_texture, // 99
  spvtools::Extension::kSPV_NV_cooperative_vector, // 100
  spvtools::Extension::kSPV_NV_shader_atomic_fp16_vector, // 101
  spvtools::Extension::kSPV_NV_raw_access_chains, // 102
  spvtools::Extension::kSPV_NV_push_constant_bank, // 103
  spvtools::Extension::kSPV_EXT_long_vector, // 104
  spvtools::Extension::kSPV_EXT_shader_64bit_indexing, // 105
  spvtools::Extension::kSPV_EXT_cooperative_matrix_maintenance1, // 106
  spvtools::Extension::kSPV_EXT_cooperative_matrix_maintenance1, // 107
  spvtools::Extension::kSPV_NV_cooperative_matrix2, // 108
  spvtools::Extension::kSPV_NV_cooperative_matrix2, // 109
  spvtools::Extension::kSPV_NV_tensor_addressing, // 110
  spvtools::Extension::kSPV_NV_cooperative_matrix_decode_vector, // 111
  spvtools::Extension::kSPV_INTEL_subgroups, // 112
  spvtools::Extension::kSPV_INTEL_media_block_io, // 113
  spvtools::Extension::kSPV_INTEL_float_controls2, // 114
  spvtools::Extension::kSPV_INTEL_shader_integer_functions2, // 115
  spvtools::Extension::kSPV_INTEL_function_pointers, // 116
  spvtools::Extension::kSPV_INTEL_inline_assembly, // 117
  spvtools::Extension::kSPV_EXT_shader_atomic_float_min_max, // 118
  spvtools::Extension::kSPV_INTEL_vector_compute, // 119
  spvtools::Extension::kSPV_KHR_expect_assume, // 120
  spvtools::Extension::kSPV_INTEL_device_side_avc_motion_estimation, // 121
  spvtools::Extension::kSPV_INTEL_variable_length_array, // 122
  spvtools::Extension::kSPV_ALTERA_fpga_memory_attributes, // 123
  spvtools::Extension::kSPV_INTEL_fpga_memory_attributes, // 124
  spvtools::Extension::kSPV_INTEL_fp_fast_math_mode, // 125
  spvtools::Extension::kSPV_ALTERA_arbitrary_precision_integers, // 126
  spvtools::Extension::kSPV_INTEL_arbitrary_precision_integers, // 127
  spvtools::Extension::kSPV_ALTERA_arbitrary_precision_floating_point, // 128
  spvtools::Extension::kSPV_INTEL_arbitrary_precision_floating_point, // 129
  spvtools::Extension::kSPV_INTEL_unstructured_loop_controls, // 130
  spvtools::Extension::kSPV_ALTERA_fpga_loop_controls, // 131
  spvtools::Extension::kSPV_INTEL_fpga_loop_controls, // 132
  spvtools::Extension::kSPV_INTEL_kernel_attributes, // 133
  spvtools::Extension::kSPV_ALTERA_fpga_memory_accesses, // 134
  spvtools::Extension::kSPV_INTEL_fpga_memory_accesses, // 135
  spvtools::Extension::kSPV_ALTERA_fpga_cluster_attributes, // 136
  spvtools::Extension::kSPV_INTEL_fpga_cluster_attributes, // 137
  spvtools::Extension::kSPV_ALTERA_loop_fuse, // 138
  spvtools::Extension::kSPV_INTEL_loop_fuse, // 139
  spvtools::Extension::kSPV_ALTERA_fpga_dsp_control, // 140
  spvtools::Extension::kSPV_INTEL_fpga_dsp_control, // 141
  spvtools::Extension::kSPV_INTEL_memory_access_aliasing, // 142
  spvtools::Extension::kSPV_ALTERA_fpga_invocation_pipelining_attributes, // 143
  spvtools::Extension::kSPV_INTEL_fpga_invocation_pipelining_attributes, // 144
  spvtools::Extension::kSPV_ALTERA_fpga_buffer_location, // 145
  spvtools::Extension::kSPV_INTEL_fpga_buffer_location, // 146
  spvtools::Extension::kSPV_ALTERA_arbitrary_precision_fixed_point, // 147
  spvtools::Extension::kSPV_INTEL_arbitrary_precision_fixed_point, // 148
  spvtools::Extension::kSPV_ALTERA_usm_storage_classes, // 149
  spvtools::Extension::kSPV_INTEL_usm_storage_classes, // 150
  spvtools::Extension::kSPV_ALTERA_runtime_aligned, // 151
  spvtools::Extension::kSPV_INTEL_runtime_aligned, // 152
  spvtools::Extension::kSPV_ALTERA_io_pipes, // 153
  spvtools::Extension::kSPV_INTEL_io_pipes, // 154
  spvtools::Extension::kSPV_ALTERA_blocking_pipes, // 155
  spvtools::Extension::kSPV_INTEL_blocking_pipes, // 156
  spvtools::Extension::kSPV_ALTERA_fpga_reg, // 157
  spvtools::Extension::kSPV_INTEL_fpga_reg, // 158
  spvtools::Extension::kSPV_KHR_integer_dot_product, // 159
  spvtools::Extension::kSPV_KHR_cooperative_matrix, // 160
  spvtools::Extension::kSPV_EXT_replicated_composites, // 161
  spvtools::Extension::kSPV_KHR_bit_instructions, // 162
  spvtools::Extension::kSPV_KHR_subgroup_rotate, // 163
  spvtools::Extension::kSPV_KHR_float_controls2, // 164
  spvtools::Extension::kSPV_KHR_fma, // 165
  spvtools::Extension::kSPV_KHR_opacity_micromap, // 166
  spvtools::Extension::kSPV_EXT_shader_atomic_float_add, // 167
  spvtools::Extension::kSPV_INTEL_long_composites, // 168
  spvtools::Extension::kSPV_EXT_optnone, // 169
  spvtools::Extension::kSPV_INTEL_optnone, // 170
  spvtools::Extension::kSPV_EXT_shader_atomic_float16_add, // 171
  spvtools::Extension::kSPV_INTEL_debug_module, // 172
  spvtools::Extension::kSPV_INTEL_bfloat16_conversion, // 173
  spvtools::Extension::kSPV_EXT_split_barrier, // 174
  spvtools::Extension::kSPV_INTEL_split_barrier, // 175
  spvtools::Extension::kSPV_EXT_arithmetic_fence, // 176
  spvtools::Extension::kSPV_ALTERA_task_sequence, // 177
  spvtools::Extension::kSPV_INTEL_task_sequence, // 178
  spvtools::Extension::kSPV_INTEL_fp_max_error, // 179
  spvtools::Extension::kSPV_ALTERA_fpga_latency_control, // 180
  spvtools::Extension::kSPV_INTEL_fpga_latency_control, // 181
  spvtools::Extension::kSPV_ALTERA_fpga_argument_interfaces, // 182
  spvtools::Extension::kSPV_INTEL_fpga_argument_interfaces, // 183
  spvtools::Extension::kSPV_INTEL_device_barrier, // 184
  spvtools::Extension::kSPV_INTEL_global_variable_host_access, // 185
  spvtools::Extension::kSPV_ALTERA_global_variable_fpga_decorations, // 186
  spvtools::Extension::kSPV_INTEL_global_variable_fpga_decorations, // 187
  spvtools::Extension::kSPV_INTEL_subgroup_bitcast_shuffle, // 188
  spvtools::Extension::kSPV_INTEL_fp_conversions, // 189
  spvtools::Extension::kSPV_INTEL_subgroup_buffer_prefetch, // 190
  spvtools::Extension::kSPV_EXT_bfloat16_arithmetic, // 191
  spvtools::Extension::kSPV_INTEL_2d_block_io, // 192
  spvtools::Extension::kSPV_INTEL_subgroup_matrix_multiply_accumulate, // 193
  spvtools::Extension::kSPV_INTEL_ternary_bitwise_function, // 194
  spvtools::Extension::kSPV_INTEL_function_variants, // 195
  spvtools::Extension::kSPV_INTEL_16bit_atomics, // 196
  spvtools::Extension::kSPV_INTEL_predicated_io, // 197
  spvtools::Extension::kSPV_INTEL_rounded_divide_sqrt, // 198
  spvtools::Extension::kSPV_INTEL_pause, // 199
  spvtools::Extension::kSPV_KHR_uniform_group_instructions, // 200
  spvtools::Extension::kSPV_INTEL_tensor_float32_conversion, // 201
  spvtools::Extension::kSPV_INTEL_masked_gather_scatter, // 202
  spvtools::Extension::kSPV_INTEL_cache_controls, // 203
  spvtools::Extension::kSPV_INTEL_maximum_registers, // 204
  spvtools::Extension::kSPV_INTEL_bindless_images, // 205
  spvtools::Extension::kSPV_VALVE_mixed_float_dot_product, // 206
  spvtools::Extension::kSPV_SAMSUNG_intrinsic, // 207
  spvtools::Extension::kSPV_KHR_no_integer_wrap_decoration, // 208
  spvtools::Extension::kSPV_NV_mesh_shader, // 209
  spvtools::Extension::kSPV_EXT_mesh_shader, // 210
  spvtools::Extension::kSPV_GOOGLE_hlsl_functionality1, // 211
  spvtools::Extension::kSPV_GOOGLE_user_type, // 212
  spvtools::Extension::kSPV_KHR_subgroup_uniform_control_flow, // 213
  spvtools::Extension::kSPV_AMD_shader_early_and_late_fragment_tests, // 214
  spvtools::Extension::kSPV_AMD_shader_early_and_late_fragment_tests, // 215
  spvtools::Extension::kSPV_EXT_shader_stencil_export, // 216
  spvtools::Extension::kSPV_KHR_maximal_reconvergence, // 217
  spvtools::Extension::kSPV_KHR_linkonce_odr, // 218
  spvtools::Extension::kSPV_KHR_storage_buffer_storage_class, // 219
  spvtools::Extension::kSPV_KHR_variable_pointers, // 220
  spvtools::Extension::kSPV_KHR_terminate_invocation, // 221
  spvtools::Extension::kSPV_KHR_relaxed_extended_instruction, // 222
  spvtools::Extension::kSPV_KHR_ray_tracing, // 223
  spvtools::Extension::kSPV_KHR_ray_query, // 224
  spvtools::Extension::kSPV_NV_ray_tracing, // 225
  spvtools::Extension::kSPV_KHR_ray_tracing, // 226
  spvtools::Extension::kSPV_KHR_ray_query, // 227
  spvtools::Extension::kSPV_NV_displacement_micromap, // 228
  spvtools::Extension::kSPV_GOOGLE_decorate_string, // 229
  spvtools::Extension::kSPV_GOOGLE_hlsl_functionality1, // 230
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
  SPV_OPERAND_TYPE_ID, // 484
  SPV_OPERAND_TYPE_OPTIONAL_IMAGE, // 485
  SPV_OPERAND_TYPE_TYPE_ID, // 486
  SPV_OPERAND_TYPE_RESULT_ID, // 487
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 488
  SPV_OPERAND_TYPE_ID, // 489
  SPV_OPERAND_TYPE_ID, // 490
  SPV_OPERAND_TYPE_ID, // 491
  SPV_OPERAND_TYPE_ID, // 492
  SPV_OPERAND_TYPE_ID, // 493
  SPV_OPERAND_TYPE_ID, // 494
  SPV_OPERAND_TYPE_ID, // 495
  SPV_OPERAND_TYPE_ID, // 496
  SPV_OPERAND_TYPE_ID, // 497
  SPV_OPERAND_TYPE_ID, // 498
  SPV_OPERAND_TYPE_ID, // 499
  SPV_OPERAND_TYPE_ID, // 500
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
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 542
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 543
  SPV_OPERAND_TYPE_TYPE_ID, // 544
  SPV_OPERAND_TYPE_RESULT_ID, // 545
  SPV_OPERAND_TYPE_ID, // 546
  SPV_OPERAND_TYPE_ID, // 547
  SPV_OPERAND_TYPE_ID, // 548
  SPV_OPERAND_TYPE_ID, // 549
  SPV_OPERAND_TYPE_ID, // 550
  SPV_OPERAND_TYPE_ID, // 551
  SPV_OPERAND_TYPE_ID, // 552
  SPV_OPERAND_TYPE_ID, // 553
  SPV_OPERAND_TYPE_ID, // 554
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 555
  SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS, // 556
  SPV_OPERAND_TYPE_ID, // 557
  SPV_OPERAND_TYPE_ID, // 558
  SPV_OPERAND_TYPE_ID, // 559
  SPV_OPERAND_TYPE_ID, // 560
  SPV_OPERAND_TYPE_ID, // 561
  SPV_OPERAND_TYPE_ID, // 562
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 563
  SPV_OPERAND_TYPE_TYPE_ID, // 564
  SPV_OPERAND_TYPE_RESULT_ID, // 565
  SPV_OPERAND_TYPE_ID, // 566
  SPV_OPERAND_TYPE_ID, // 567
  SPV_OPERAND_TYPE_ID, // 568
  SPV_OPERAND_TYPE_ID, // 569
  SPV_OPERAND_TYPE_ID, // 570
  SPV_OPERAND_TYPE_ID, // 571
  SPV_OPERAND_TYPE_ID, // 572
  SPV_OPERAND_TYPE_ID, // 573
  SPV_OPERAND_TYPE_ID, // 574
  SPV_OPERAND_TYPE_ID, // 575
  SPV_OPERAND_TYPE_ID, // 576
  SPV_OPERAND_TYPE_ID, // 577
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 578
  SPV_OPERAND_TYPE_OPTIONAL_COOPERATIVE_MATRIX_OPERANDS, // 579
  SPV_OPERAND_TYPE_ID, // 580
  SPV_OPERAND_TYPE_ID, // 581
  SPV_OPERAND_TYPE_ID, // 582
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 583
  SPV_OPERAND_TYPE_TYPE_ID, // 584
  SPV_OPERAND_TYPE_RESULT_ID, // 585
  SPV_OPERAND_TYPE_ID, // 586
  SPV_OPERAND_TYPE_ID, // 587
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 588
  SPV_OPERAND_TYPE_ID, // 589
  SPV_OPERAND_TYPE_ID, // 590
  SPV_OPERAND_TYPE_ID, // 591
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 592
  SPV_OPERAND_TYPE_ID, // 593
  SPV_OPERAND_TYPE_ID, // 594
  SPV_OPERAND_TYPE_ID, // 595
  SPV_OPERAND_TYPE_ID, // 596
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 597
  SPV_OPERAND_TYPE_ID, // 598
  SPV_OPERAND_TYPE_ID, // 599
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 600
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 601
  SPV_OPERAND_TYPE_ID, // 602
  SPV_OPERAND_TYPE_ID, // 603
  SPV_OPERAND_TYPE_ID, // 604
  SPV_OPERAND_TYPE_ID, // 605
  SPV_OPERAND_TYPE_ID, // 606
  SPV_OPERAND_TYPE_ID, // 607
  SPV_OPERAND_TYPE_ID, // 608
  SPV_OPERAND_TYPE_ID, // 609
  SPV_OPERAND_TYPE_ID, // 610
  SPV_OPERAND_TYPE_ID, // 611
  SPV_OPERAND_TYPE_ID, // 612
  SPV_OPERAND_TYPE_ID, // 613
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 614
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 615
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
  SPV_OPERAND_TYPE_ID, // 626
  SPV_OPERAND_TYPE_ID, // 627
  SPV_OPERAND_TYPE_ID, // 628
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 629
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 630
  SPV_OPERAND_TYPE_RESULT_ID, // 631
  SPV_OPERAND_TYPE_ID, // 632
  SPV_OPERAND_TYPE_SCOPE_ID, // 633
  SPV_OPERAND_TYPE_ID, // 634
  SPV_OPERAND_TYPE_ID, // 635
  SPV_OPERAND_TYPE_TYPE_ID, // 636
  SPV_OPERAND_TYPE_RESULT_ID, // 637
  SPV_OPERAND_TYPE_ID, // 638
  SPV_OPERAND_TYPE_ID, // 639
  SPV_OPERAND_TYPE_ID, // 640
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 641
  SPV_OPERAND_TYPE_ID, // 642
  SPV_OPERAND_TYPE_ID, // 643
  SPV_OPERAND_TYPE_ID, // 644
  SPV_OPERAND_TYPE_ID, // 645
  SPV_OPERAND_TYPE_OPTIONAL_MEMORY_ACCESS, // 646
  SPV_OPERAND_TYPE_TYPE_ID, // 647
  SPV_OPERAND_TYPE_RESULT_ID, // 648
  SPV_OPERAND_TYPE_ID, // 649
  SPV_OPERAND_TYPE_COOPERATIVE_MATRIX_REDUCE, // 650
  SPV_OPERAND_TYPE_ID, // 651
  SPV_OPERAND_TYPE_TYPE_ID, // 652
  SPV_OPERAND_TYPE_RESULT_ID, // 653
  SPV_OPERAND_TYPE_ID, // 654
  SPV_OPERAND_TYPE_ID, // 655
  SPV_OPERAND_TYPE_ID, // 656
  SPV_OPERAND_TYPE_MEMORY_ACCESS, // 657
  SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS, // 658
  SPV_OPERAND_TYPE_ID, // 659
  SPV_OPERAND_TYPE_ID, // 660
  SPV_OPERAND_TYPE_ID, // 661
  SPV_OPERAND_TYPE_MEMORY_ACCESS, // 662
  SPV_OPERAND_TYPE_TENSOR_ADDRESSING_OPERANDS, // 663
  SPV_OPERAND_TYPE_RESULT_ID, // 664
  SPV_OPERAND_TYPE_ID, // 665
  SPV_OPERAND_TYPE_ID, // 666
  SPV_OPERAND_TYPE_VARIABLE_ID, // 667
  SPV_OPERAND_TYPE_TYPE_ID, // 668
  SPV_OPERAND_TYPE_RESULT_ID, // 669
  SPV_OPERAND_TYPE_ID, // 670
  SPV_OPERAND_TYPE_ID, // 671
  SPV_OPERAND_TYPE_ID, // 672
  SPV_OPERAND_TYPE_ID, // 673
  SPV_OPERAND_TYPE_OPTIONAL_RAW_ACCESS_CHAIN_OPERANDS, // 674
  SPV_OPERAND_TYPE_ID, // 675
  SPV_OPERAND_TYPE_ID, // 676
  SPV_OPERAND_TYPE_ID, // 677
  SPV_OPERAND_TYPE_ID, // 678
  SPV_OPERAND_TYPE_ID, // 679
  SPV_OPERAND_TYPE_TYPE_ID, // 680
  SPV_OPERAND_TYPE_RESULT_ID, // 681
  SPV_OPERAND_TYPE_ID, // 682
  SPV_OPERAND_TYPE_ID, // 683
  SPV_OPERAND_TYPE_LITERAL_STRING, // 684
  SPV_OPERAND_TYPE_LITERAL_STRING, // 685
  SPV_OPERAND_TYPE_TYPE_ID, // 686
  SPV_OPERAND_TYPE_RESULT_ID, // 687
  SPV_OPERAND_TYPE_ID, // 688
  SPV_OPERAND_TYPE_ID, // 689
  SPV_OPERAND_TYPE_ID, // 690
  SPV_OPERAND_TYPE_ID, // 691
  SPV_OPERAND_TYPE_ID, // 692
  SPV_OPERAND_TYPE_ID, // 693
  SPV_OPERAND_TYPE_ID, // 694
  SPV_OPERAND_TYPE_TYPE_ID, // 695
  SPV_OPERAND_TYPE_RESULT_ID, // 696
  SPV_OPERAND_TYPE_ID, // 697
  SPV_OPERAND_TYPE_ID, // 698
  SPV_OPERAND_TYPE_ID, // 699
  SPV_OPERAND_TYPE_ID, // 700
  SPV_OPERAND_TYPE_ID, // 701
  SPV_OPERAND_TYPE_ID, // 702
  SPV_OPERAND_TYPE_ID, // 703
  SPV_OPERAND_TYPE_ID, // 704
  SPV_OPERAND_TYPE_TYPE_ID, // 705
  SPV_OPERAND_TYPE_RESULT_ID, // 706
  SPV_OPERAND_TYPE_ID, // 707
  SPV_OPERAND_TYPE_ID, // 708
  SPV_OPERAND_TYPE_ID, // 709
  SPV_OPERAND_TYPE_ID, // 710
  SPV_OPERAND_TYPE_ID, // 711
  SPV_OPERAND_TYPE_ID, // 712
  SPV_OPERAND_TYPE_ID, // 713
  SPV_OPERAND_TYPE_ID, // 714
  SPV_OPERAND_TYPE_ID, // 715
  SPV_OPERAND_TYPE_ID, // 716
  SPV_OPERAND_TYPE_ID, // 717
  SPV_OPERAND_TYPE_TYPE_ID, // 718
  SPV_OPERAND_TYPE_RESULT_ID, // 719
  SPV_OPERAND_TYPE_ID, // 720
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 721
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 722
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 723
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 724
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 725
  SPV_OPERAND_TYPE_TYPE_ID, // 726
  SPV_OPERAND_TYPE_RESULT_ID, // 727
  SPV_OPERAND_TYPE_ID, // 728
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 729
  SPV_OPERAND_TYPE_ID, // 730
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 731
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 732
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 733
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 734
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 735
  SPV_OPERAND_TYPE_TYPE_ID, // 736
  SPV_OPERAND_TYPE_RESULT_ID, // 737
  SPV_OPERAND_TYPE_ID, // 738
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 739
  SPV_OPERAND_TYPE_ID, // 740
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 741
  SPV_OPERAND_TYPE_VARIABLE_ID, // 742
  SPV_OPERAND_TYPE_TYPE_ID, // 743
  SPV_OPERAND_TYPE_RESULT_ID, // 744
  SPV_OPERAND_TYPE_ID, // 745
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 746
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 747
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 748
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 749
  SPV_OPERAND_TYPE_TYPE_ID, // 750
  SPV_OPERAND_TYPE_RESULT_ID, // 751
  SPV_OPERAND_TYPE_ID, // 752
  SPV_OPERAND_TYPE_ID, // 753
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 754
  SPV_OPERAND_TYPE_ID, // 755
  SPV_OPERAND_TYPE_ID, // 756
  SPV_OPERAND_TYPE_ID, // 757
  SPV_OPERAND_TYPE_ID, // 758
  SPV_OPERAND_TYPE_ID, // 759
  SPV_OPERAND_TYPE_ID, // 760
  SPV_OPERAND_TYPE_ID, // 761
  SPV_OPERAND_TYPE_ID, // 762
  SPV_OPERAND_TYPE_ID, // 763
  SPV_OPERAND_TYPE_ID, // 764
  SPV_OPERAND_TYPE_ID, // 765
  SPV_OPERAND_TYPE_ID, // 766
  SPV_OPERAND_TYPE_ID, // 767
  SPV_OPERAND_TYPE_ID, // 768
  SPV_OPERAND_TYPE_ID, // 769
  SPV_OPERAND_TYPE_ID, // 770
  SPV_OPERAND_TYPE_ID, // 771
  SPV_OPERAND_TYPE_ID, // 772
  SPV_OPERAND_TYPE_ID, // 773
  SPV_OPERAND_TYPE_TYPE_ID, // 774
  SPV_OPERAND_TYPE_RESULT_ID, // 775
  SPV_OPERAND_TYPE_ID, // 776
  SPV_OPERAND_TYPE_ID, // 777
  SPV_OPERAND_TYPE_ID, // 778
  SPV_OPERAND_TYPE_ID, // 779
  SPV_OPERAND_TYPE_OPTIONAL_MATRIX_MULTIPLY_ACCUMULATE_OPERANDS, // 780
  SPV_OPERAND_TYPE_ID, // 781
  SPV_OPERAND_TYPE_EXECUTION_MODEL, // 782
  SPV_OPERAND_TYPE_ID, // 783
  SPV_OPERAND_TYPE_LITERAL_STRING, // 784
  SPV_OPERAND_TYPE_VARIABLE_ID, // 785
  SPV_OPERAND_TYPE_ID, // 786
  SPV_OPERAND_TYPE_CAPABILITY, // 787
  SPV_OPERAND_TYPE_TYPE_ID, // 788
  SPV_OPERAND_TYPE_RESULT_ID, // 789
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 790
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 791
  SPV_OPERAND_TYPE_TYPE_ID, // 792
  SPV_OPERAND_TYPE_RESULT_ID, // 793
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 794
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 795
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 796
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 797
  SPV_OPERAND_TYPE_TYPE_ID, // 798
  SPV_OPERAND_TYPE_RESULT_ID, // 799
  SPV_OPERAND_TYPE_VARIABLE_CAPABILITY, // 800
  SPV_OPERAND_TYPE_TYPE_ID, // 801
  SPV_OPERAND_TYPE_RESULT_ID, // 802
  SPV_OPERAND_TYPE_ID, // 803
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 804
  SPV_OPERAND_TYPE_ID, // 805
  SPV_OPERAND_TYPE_ID, // 806
  SPV_OPERAND_TYPE_ID, // 807
  SPV_OPERAND_TYPE_ID, // 808
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 809
  SPV_OPERAND_TYPE_ID, // 810
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 811
  SPV_OPERAND_TYPE_VARIABLE_ID, // 812
  SPV_OPERAND_TYPE_ID, // 813
  SPV_OPERAND_TYPE_ID, // 814
  SPV_OPERAND_TYPE_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING, // 815
  SPV_OPERAND_TYPE_ID, // 816
  SPV_OPERAND_TYPE_STORAGE_CLASS, // 817
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 818
  SPV_OPERAND_TYPE_ID, // 819
  SPV_OPERAND_TYPE_DEBUG_TYPE_QUALIFIER, // 820
  SPV_OPERAND_TYPE_ID, // 821
  SPV_OPERAND_TYPE_ID, // 822
  SPV_OPERAND_TYPE_ID, // 823
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 824
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 825
  SPV_OPERAND_TYPE_ID, // 826
  SPV_OPERAND_TYPE_ID, // 827
  SPV_OPERAND_TYPE_ID, // 828
  SPV_OPERAND_TYPE_ID, // 829
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 830
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 831
  SPV_OPERAND_TYPE_ID, // 832
  SPV_OPERAND_TYPE_ID, // 833
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 834
  SPV_OPERAND_TYPE_VARIABLE_ID, // 835
  SPV_OPERAND_TYPE_ID, // 836
  SPV_OPERAND_TYPE_DEBUG_COMPOSITE_TYPE, // 837
  SPV_OPERAND_TYPE_ID, // 838
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 839
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 840
  SPV_OPERAND_TYPE_ID, // 841
  SPV_OPERAND_TYPE_ID, // 842
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 843
  SPV_OPERAND_TYPE_VARIABLE_ID, // 844
  SPV_OPERAND_TYPE_ID, // 845
  SPV_OPERAND_TYPE_ID, // 846
  SPV_OPERAND_TYPE_ID, // 847
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 848
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 849
  SPV_OPERAND_TYPE_ID, // 850
  SPV_OPERAND_TYPE_ID, // 851
  SPV_OPERAND_TYPE_ID, // 852
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 853
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 854
  SPV_OPERAND_TYPE_ID, // 855
  SPV_OPERAND_TYPE_ID, // 856
  SPV_OPERAND_TYPE_ID, // 857
  SPV_OPERAND_TYPE_ID, // 858
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 859
  SPV_OPERAND_TYPE_ID, // 860
  SPV_OPERAND_TYPE_ID, // 861
  SPV_OPERAND_TYPE_ID, // 862
  SPV_OPERAND_TYPE_ID, // 863
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 864
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 865
  SPV_OPERAND_TYPE_ID, // 866
  SPV_OPERAND_TYPE_ID, // 867
  SPV_OPERAND_TYPE_ID, // 868
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 869
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 870
  SPV_OPERAND_TYPE_ID, // 871
  SPV_OPERAND_TYPE_ID, // 872
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 873
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 874
  SPV_OPERAND_TYPE_VARIABLE_ID, // 875
  SPV_OPERAND_TYPE_ID, // 876
  SPV_OPERAND_TYPE_ID, // 877
  SPV_OPERAND_TYPE_ID, // 878
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 879
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 880
  SPV_OPERAND_TYPE_ID, // 881
  SPV_OPERAND_TYPE_ID, // 882
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 883
  SPV_OPERAND_TYPE_ID, // 884
  SPV_OPERAND_TYPE_ID, // 885
  SPV_OPERAND_TYPE_ID, // 886
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 887
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 888
  SPV_OPERAND_TYPE_ID, // 889
  SPV_OPERAND_TYPE_ID, // 890
  SPV_OPERAND_TYPE_DEBUG_INFO_FLAGS, // 891
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 892
  SPV_OPERAND_TYPE_ID, // 893
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 894
  SPV_OPERAND_TYPE_ID, // 895
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 896
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 897
  SPV_OPERAND_TYPE_ID, // 898
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 899
  SPV_OPERAND_TYPE_ID, // 900
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 901
  SPV_OPERAND_TYPE_ID, // 902
  SPV_OPERAND_TYPE_ID, // 903
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 904
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 905
  SPV_OPERAND_TYPE_ID, // 906
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 907
  SPV_OPERAND_TYPE_ID, // 908
  SPV_OPERAND_TYPE_ID, // 909
  SPV_OPERAND_TYPE_ID, // 910
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 911
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 912
  SPV_OPERAND_TYPE_ID, // 913
  SPV_OPERAND_TYPE_OPTIONAL_LITERAL_INTEGER, // 914
  SPV_OPERAND_TYPE_DEBUG_OPERATION, // 915
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 916
  SPV_OPERAND_TYPE_ID, // 917
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 918
  SPV_OPERAND_TYPE_ID, // 919
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 920
  SPV_OPERAND_TYPE_ID, // 921
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 922
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 923
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 924
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 925
  SPV_OPERAND_TYPE_ID, // 926
  SPV_OPERAND_TYPE_ID, // 927
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 928
  SPV_OPERAND_TYPE_ID, // 929
  SPV_OPERAND_TYPE_ID, // 930
  SPV_OPERAND_TYPE_ID, // 931
  SPV_OPERAND_TYPE_ID, // 932
  SPV_OPERAND_TYPE_ID, // 933
  SPV_OPERAND_TYPE_ID, // 934
  SPV_OPERAND_TYPE_ID, // 935
  SPV_OPERAND_TYPE_ID, // 936
  SPV_OPERAND_TYPE_VARIABLE_ID, // 937
  SPV_OPERAND_TYPE_ID, // 938
  SPV_OPERAND_TYPE_ID, // 939
  SPV_OPERAND_TYPE_ID, // 940
  SPV_OPERAND_TYPE_ID, // 941
  SPV_OPERAND_TYPE_ID, // 942
  SPV_OPERAND_TYPE_ID, // 943
  SPV_OPERAND_TYPE_ID, // 944
  SPV_OPERAND_TYPE_ID, // 945
  SPV_OPERAND_TYPE_ID, // 946
  SPV_OPERAND_TYPE_VARIABLE_ID, // 947
  SPV_OPERAND_TYPE_ID, // 948
  SPV_OPERAND_TYPE_ID, // 949
  SPV_OPERAND_TYPE_ID, // 950
  SPV_OPERAND_TYPE_ID, // 951
  SPV_OPERAND_TYPE_ID, // 952
  SPV_OPERAND_TYPE_ID, // 953
  SPV_OPERAND_TYPE_ID, // 954
  SPV_OPERAND_TYPE_ID, // 955
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 956
  SPV_OPERAND_TYPE_ID, // 957
  SPV_OPERAND_TYPE_ID, // 958
  SPV_OPERAND_TYPE_ID, // 959
  SPV_OPERAND_TYPE_ID, // 960
  SPV_OPERAND_TYPE_VARIABLE_ID, // 961
  SPV_OPERAND_TYPE_ID, // 962
  SPV_OPERAND_TYPE_ID, // 963
  SPV_OPERAND_TYPE_ID, // 964
  SPV_OPERAND_TYPE_ID, // 965
  SPV_OPERAND_TYPE_ID, // 966
  SPV_OPERAND_TYPE_ID, // 967
  SPV_OPERAND_TYPE_ID, // 968
  SPV_OPERAND_TYPE_ID, // 969
  SPV_OPERAND_TYPE_ID, // 970
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 971
  SPV_OPERAND_TYPE_ID, // 972
  SPV_OPERAND_TYPE_ID, // 973
  SPV_OPERAND_TYPE_ID, // 974
  SPV_OPERAND_TYPE_ID, // 975
  SPV_OPERAND_TYPE_ID, // 976
  SPV_OPERAND_TYPE_ID, // 977
  SPV_OPERAND_TYPE_ID, // 978
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 979
  SPV_OPERAND_TYPE_ID, // 980
  SPV_OPERAND_TYPE_ID, // 981
  SPV_OPERAND_TYPE_ID, // 982
  SPV_OPERAND_TYPE_VARIABLE_ID, // 983
  SPV_OPERAND_TYPE_ID, // 984
  SPV_OPERAND_TYPE_ID, // 985
  SPV_OPERAND_TYPE_ID, // 986
  SPV_OPERAND_TYPE_ID, // 987
  SPV_OPERAND_TYPE_ID, // 988
  SPV_OPERAND_TYPE_ID, // 989
  SPV_OPERAND_TYPE_ID, // 990
  SPV_OPERAND_TYPE_ID, // 991
  SPV_OPERAND_TYPE_ID, // 992
  SPV_OPERAND_TYPE_ID, // 993
  SPV_OPERAND_TYPE_ID, // 994
  SPV_OPERAND_TYPE_ID, // 995
  SPV_OPERAND_TYPE_ID, // 996
  SPV_OPERAND_TYPE_ID, // 997
  SPV_OPERAND_TYPE_ID, // 998
  SPV_OPERAND_TYPE_ID, // 999
  SPV_OPERAND_TYPE_ID, // 1000
  SPV_OPERAND_TYPE_ID, // 1001
  SPV_OPERAND_TYPE_ID, // 1002
  SPV_OPERAND_TYPE_ID, // 1003
  SPV_OPERAND_TYPE_ID, // 1004
  SPV_OPERAND_TYPE_ID, // 1005
  SPV_OPERAND_TYPE_ID, // 1006
  SPV_OPERAND_TYPE_ID, // 1007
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
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1051
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1052
  SPV_OPERAND_TYPE_ID, // 1053
  SPV_OPERAND_TYPE_SOURCE_LANGUAGE, // 1054
  SPV_OPERAND_TYPE_ID, // 1055
  SPV_OPERAND_TYPE_ID, // 1056
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_BASE_TYPE_ATTRIBUTE_ENCODING, // 1057
  SPV_OPERAND_TYPE_ID, // 1058
  SPV_OPERAND_TYPE_STORAGE_CLASS, // 1059
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1060
  SPV_OPERAND_TYPE_ID, // 1061
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_TYPE_QUALIFIER, // 1062
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1063
  SPV_OPERAND_TYPE_ID, // 1064
  SPV_OPERAND_TYPE_VARIABLE_ID, // 1065
  SPV_OPERAND_TYPE_ID, // 1066
  SPV_OPERAND_TYPE_ID, // 1067
  SPV_OPERAND_TYPE_ID, // 1068
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1069
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1070
  SPV_OPERAND_TYPE_ID, // 1071
  SPV_OPERAND_TYPE_ID, // 1072
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1073
  SPV_OPERAND_TYPE_VARIABLE_ID, // 1074
  SPV_OPERAND_TYPE_ID, // 1075
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_COMPOSITE_TYPE, // 1076
  SPV_OPERAND_TYPE_ID, // 1077
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1078
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1079
  SPV_OPERAND_TYPE_ID, // 1080
  SPV_OPERAND_TYPE_ID, // 1081
  SPV_OPERAND_TYPE_ID, // 1082
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1083
  SPV_OPERAND_TYPE_VARIABLE_ID, // 1084
  SPV_OPERAND_TYPE_ID, // 1085
  SPV_OPERAND_TYPE_ID, // 1086
  SPV_OPERAND_TYPE_ID, // 1087
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1088
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1089
  SPV_OPERAND_TYPE_ID, // 1090
  SPV_OPERAND_TYPE_ID, // 1091
  SPV_OPERAND_TYPE_ID, // 1092
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1093
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 1094
  SPV_OPERAND_TYPE_ID, // 1095
  SPV_OPERAND_TYPE_ID, // 1096
  SPV_OPERAND_TYPE_ID, // 1097
  SPV_OPERAND_TYPE_ID, // 1098
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1099
  SPV_OPERAND_TYPE_ID, // 1100
  SPV_OPERAND_TYPE_ID, // 1101
  SPV_OPERAND_TYPE_ID, // 1102
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1103
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1104
  SPV_OPERAND_TYPE_ID, // 1105
  SPV_OPERAND_TYPE_ID, // 1106
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1107
  SPV_OPERAND_TYPE_ID, // 1108
  SPV_OPERAND_TYPE_ID, // 1109
  SPV_OPERAND_TYPE_ID, // 1110
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1111
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1112
  SPV_OPERAND_TYPE_ID, // 1113
  SPV_OPERAND_TYPE_ID, // 1114
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1115
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1116
  SPV_OPERAND_TYPE_ID, // 1117
  SPV_OPERAND_TYPE_OPTIONAL_ID, // 1118
  SPV_OPERAND_TYPE_ID, // 1119
  SPV_OPERAND_TYPE_ID, // 1120
  SPV_OPERAND_TYPE_ID, // 1121
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1122
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1123
  SPV_OPERAND_TYPE_ID, // 1124
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS, // 1125
  SPV_OPERAND_TYPE_OPTIONAL_LITERAL_INTEGER, // 1126
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_OPERATION, // 1127
  SPV_OPERAND_TYPE_VARIABLE_LITERAL_INTEGER, // 1128
  SPV_OPERAND_TYPE_ID, // 1129
  SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_IMPORTED_ENTITY, // 1130
  SPV_OPERAND_TYPE_ID, // 1131
  SPV_OPERAND_TYPE_ID, // 1132
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1133
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1134
  SPV_OPERAND_TYPE_ID, // 1135
  SPV_OPERAND_TYPE_ID, // 1136
  SPV_OPERAND_TYPE_ID, // 1137
  SPV_OPERAND_TYPE_ID, // 1138
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1139
  SPV_OPERAND_TYPE_ID, // 1140
  SPV_OPERAND_TYPE_ID, // 1141
  SPV_OPERAND_TYPE_ID, // 1142
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1143
  SPV_OPERAND_TYPE_ID, // 1144
  SPV_OPERAND_TYPE_ID, // 1145
  SPV_OPERAND_TYPE_LITERAL_INTEGER, // 1146
  SPV_OPERAND_TYPE_ID, // 1147
  SPV_OPERAND_TYPE_ID, // 1148
  SPV_OPERAND_TYPE_ID, // 1149
  SPV_OPERAND_TYPE_FP_ROUNDING_MODE, // 1150
};
