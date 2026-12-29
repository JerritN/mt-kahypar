set(preprocessing_dir "${PROJECT_SOURCE_DIR}/mt-kahypar/partition/preprocessing")

target_sources(mtkahypar_tests PRIVATE
        louvain_test.cc
        path_mapping_test.cc
        edge_occurrences_test.cc
        "${preprocessing_dir}/natural_cuts/consensus/edge_occurrences.cpp"
        "${preprocessing_dir}/natural_cuts/consensus/path_mapping.cpp")

if (KAHYPAR_ENABLE_GRAPH_PARTITIONING_FEATURES)
    target_sources(mtkahypar_tests PRIVATE
            degree_two_paths_test.cc
            "${preprocessing_dir}/sparsification/degree_two_paths.cpp")
endif()
