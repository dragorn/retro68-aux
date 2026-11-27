# Install libubox's headers and static libraries into STAGE.
#
#   cmake -DSOURCE=src -DBINARY=build -DSTAGE=stage -P install.cmake

file(GLOB headers ${SOURCE}/*.h)
list(FILTER headers EXCLUDE REGEX "-priv\\.h$")
file(INSTALL ${headers} DESTINATION ${STAGE}/include/libubox)
file(INSTALL ${BINARY}/libubox.a ${BINARY}/libblobmsg_json.a ${BINARY}/libjson_script.a
    DESTINATION ${STAGE}/lib)
