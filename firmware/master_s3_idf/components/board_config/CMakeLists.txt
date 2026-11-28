# board_config — генерация board_config.h из JSON-профиля платы.
# Профиль задается переменной BOARD_PROFILE (путь к boards/<имя>.json)
# в корневом CMakeLists.txt проекта до include(project.cmake).

idf_component_register(INCLUDE_DIRS "include" PRIV_REQUIRES)

# Путь к профилю платы (задается родительским проектом)
if(NOT DEFINED BOARD_PROFILE)
    message(FATAL_ERROR "board_config: BOARD_PROFILE не задан. Укажите путь к boards/<имя>.json в CMakeLists.txt проекта.")
endif()

get_filename_component(BOARD_PROFILE_ABS "${BOARD_PROFILE}" ABSOLUTE BASE_DIR "${CMAKE_SOURCE_DIR}")

if(NOT EXISTS "${BOARD_PROFILE_ABS}")
    message(FATAL_ERROR "board_config: профиль не найден: ${BOARD_PROFILE_ABS}")
endif()

# Путь к генератору (репозиторий корня: 4 уровня выше components/board_config/)
get_filename_component(GEN_BOARD_CONFIG_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/../../../../boards/scripts/gen_board_config.py" ABSOLUTE)

# Выходной файл: board_config.h в бинарной директории компонента
set(BOARD_CONFIG_H "${CMAKE_CURRENT_BINARY_DIR}/board_config.h")

# Генерация board_config.h при сборке
add_custom_command(
    OUTPUT "${BOARD_CONFIG_H}"
    COMMAND ${Python3_EXECUTABLE} "${GEN_BOARD_CONFIG_SCRIPT}" "${BOARD_PROFILE_ABS}" "${BOARD_CONFIG_H}"
    DEPENDS "${BOARD_PROFILE_ABS}" "${GEN_BOARD_CONFIG_SCRIPT}"
    COMMENT "Генерация board_config.h из ${BOARD_PROFILE}"
    VERBATIM
)

add_custom_target(board_config_gen DEPENDS "${BOARD_CONFIG_H}")

# Директория с сгенерированным заголовком доступна для включения (INTERFACE для компонента без исходников)
target_include_directories(${COMPONENT_LIB} INTERFACE "${CMAKE_CURRENT_BINARY_DIR}")

# Все зависимости ждут génération
add_dependencies(${COMPONENT_LIB} board_config_gen)
