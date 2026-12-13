# OneWire Arduino library (fetched into deps/OneWire) as an ESP-IDF component
idf_component_register(SRCS "../../deps/OneWire/OneWire.cpp"
                       INCLUDE_DIRS "../../deps/OneWire"
                       REQUIRES arduino)
