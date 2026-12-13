add_library(vgmb_core STATIC
        src/Manifest.cpp
                src/BundleWriter.cpp
                        )

                        target_include_directories(vgmb_core PUBLIC
                            ${CMAKE_CURRENT_SOURCE_DIR}/include)