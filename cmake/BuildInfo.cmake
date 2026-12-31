# Run at the start of every build, so the date shown in the plugin is the date of the build and not of the last setup.
string(TIMESTAMP SECONDS "%s" UTC)
set(NUMBER 0)
if("$ENV{GITHUB_RUN_NUMBER}" MATCHES "^[0-9]+$")
  set(NUMBER "$ENV{GITHUB_RUN_NUMBER}")
endif()
file(WRITE "${OUT}" "#include \"BuildInfo.h\"\nconst char* const buildinfo::version = \"${VERSION}\";\nconst int buildinfo::number = ${NUMBER};\nconst long long buildinfo::seconds = ${SECONDS}LL;\n")
