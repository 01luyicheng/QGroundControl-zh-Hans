# ============================================================================
# Fact System Module
# Parameter management and data binding infrastructure
# ============================================================================

target_sources(
    ${CMAKE_PROJECT_NAME}
    PRIVATE
        BulkRefreshJob.cc
        BulkRefreshJob.h
        Fact.cc
        Fact.h
        FactGroup.cc
        FactGroup.h
        FactGroupListModel.cc
        FactGroupListModel.h
        FactGroupWithId.cc
        FactGroupWithId.h
        FactMetaData.cc
        FactMetaData.h
        ParameterManager.cc
        ParameterManager.h
        ParamZhTranslator.cc
        ParamZhTranslator.h
        SettingsFact.cc
        SettingsFact.h
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# ----------------------------------------------------------------------------
# Parameter zh-Hans description dictionary (read by ParamZhTranslator)
# ----------------------------------------------------------------------------
qt_add_resources(
    ${CMAKE_PROJECT_NAME} paramzh_translations
    PREFIX "/FactSystem"
    FILES
        paramstrings_zhHans.json
)

# ----------------------------------------------------------------------------
# Fact Controls UI
# ----------------------------------------------------------------------------
add_subdirectory(FactControls)
