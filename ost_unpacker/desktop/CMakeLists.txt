add_executable(ost-unpacker MACOSX_BUNDLE
        src/main.cpp
                src/ui/MainWindow.cpp)

                target_link_libraries(ost-unpacker PRIVATE
                    vgmb_core)

                    if(APPLE)
                        set_target_properties(ost-unpacker PROPERTIES
                                    MACOSX_BUNDLE_BUNDLE_NAME "OST Unpacker"
                                                MACOSX_BUNDLE_GUI_IDENTIFIER "com.yourname.ostunpacker"
                                                        )

                                                        elseif(UNIX)
                                                            # Linux-specific libraries (like pthreads or X11/Wayland) go here

                                                            endif()