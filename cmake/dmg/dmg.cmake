function(x_generate_dmg target version)
  # Just for Qt 6.5 or later
  if(NOT QT_VERSION VERSION_LESS "6.5.0")
    add_custom_target(
      ${target}_dmg
      # Fail early if the translations were not copied into the bundle. Otherwise the dmg would
      # be published without any .qm file and language switching would silently not work.
      COMMAND sh -c "ls $<TARGET_BUNDLE_DIR:${target}>/Contents/Resources/translations/*.qm"
      COMMAND ${MACDEPLOYQT_EXECUTABLE} "${target}.app" "-dmg"
      COMMAND ${CMAKE_COMMAND} -E rename "${target}.dmg" "${X_ASSET_NAME}.dmg" "||" true
      COMMENT "Making dmg..."
      WORKING_DIRECTORY $<TARGET_BUNDLE_DIR:${target}>/..)
    # Make sure the app (and its POST_BUILD translation copy) is up to date before packaging,
    # even when the dmg target is built on its own.
    add_dependencies(${target}_dmg ${target})
  else()
    add_custom_target(
      ${target}_dmg
      COMMAND ${CMAKE_COMMAND} -E echo "Qt 6.5 or later is required for dmg generation."
      COMMENT "Making dmg...")
  endif()
endfunction()
