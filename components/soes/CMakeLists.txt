idf_component_register(SRCS "soes.c"
                            "ecat_slv.c"
                            "esc_coe.c"
                            "esc_foe.c"
                            "esc.c"
                    INCLUDE_DIRS "include"

                    REQUIRES "SPI_funcs")
