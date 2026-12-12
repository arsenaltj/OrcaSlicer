get_filename_component(_TEST_NAME ${CMAKE_CURRENT_LIST_DIR} NAME)
add_executable(${_TEST_NAME}_tests 
	../local_print_recipe_fixture.hpp
	../../src/slic3r/GUI/AI/Orca/OrcaParameterProposalAdapter.cpp
	../../src/slic3r/GUI/AI/Orca/OrcaTrialSliceExecutor.cpp
	../../src/slic3r/GUI/AI/Orca/SmartSliceApplier.cpp
	../../src/slic3r/GUI/AI/Orca/OrcaModelPreparation.cpp
	${_TEST_NAME}_tests.cpp
	test_orca_slicing_preview.cpp
	../../src/orca_mobile_slicing_sdk/project_support.cpp
	../../src/orca_mobile_slicing_sdk/geometry_tools_support.cpp
	../../src/orca_mobile_slicing_sdk/engine.cpp
	../../src/orca_mobile_slicing_sdk/recommendation_support.cpp
	../../src/orca_mobile_slicing_sdk/smart_slice_bridge.cpp
	test_helpers.cpp
	test_helpers.hpp
	test_adaptive_pressure_advance.cpp
	test_bridge.cpp
	test_calib.cpp
	test_cooling.cpp
	test_extrusion_entity.cpp
	test_extrusion_processor.cpp
	test_exclusion_volumes.cpp
	test_fan_mover.cpp
	test_fill.cpp
	test_flow.cpp
	test_gcode_processor.cpp
	test_gcode_statistics.cpp
	test_gcode_timing.cpp
	test_gcode.cpp
	test_gcodeprocessor.cpp
	test_gcodewriter.cpp
	test_imex_mode_gcode.cpp
	test_imex_slice_offset.cpp
	test_model.cpp
	test_multifilament.cpp
	test_multimaterial_segmentation.cpp
	test_painted_modifier.cpp
	test_perimeters.cpp
	# Seam geometry and pipeline regressions share the existing Print fixtures.
	test_precise_seam.cpp
	test_seam_placer.cpp
	test_spiral_vase.cpp
	test_print.cpp
	test_printobject.cpp
	test_mixed_filament.cpp
	test_color_projection.cpp
	test_color_surface_binding.cpp
	test_skirt_brim.cpp
	test_slicing_pipeline_hook.cpp
	test_smart_slicing_trial_executor.cpp
	test_support_material.cpp
	test_texture_displacement.cpp
	test_tree_support.cpp
	test_trianglemesh.cpp
	test_wipe.cpp
	test_wipe_tower.cpp
	)
target_link_libraries(${_TEST_NAME}_tests test_common libslic3r OrcaSlicer::SmartSlicing Catch2::Catch2WithMain)
if(WIN32)
    # Snapshot identity tests use the existing OpenSSL SHA-256 implementation.
    target_link_libraries(${_TEST_NAME}_tests Crypt32)
endif()
set_property(TARGET ${_TEST_NAME}_tests PROPERTY FOLDER "tests")

orcaslicer_copy_test_dlls()

orcaslicer_discover_tests(${_TEST_NAME}_tests)
