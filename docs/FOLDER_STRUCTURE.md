# Folder Structure

```
.
├─ CMakeLists.txt
├─ CMakePresets.json
├─ vcpkg.json
├─ README.md
├─ migrations/
│  └─ 001_init.sql
├─ docs/
│  ├─ HLD.md
│  ├─ LLD.md
│  ├─ UML.md
│  ├─ API.md
│  ├─ DB_SCHEMA.md
│  ├─ DEPLOYMENT.md
│  └─ S3_COMPAT.md
├─ src/
│  ├─ CMakeLists.txt
│  ├─ main.cpp
│  ├─ api/
│  ├─ auth/
│  ├─ billing/
│  ├─ database/
│  ├─ metering/
│  ├─ storage/
│  └─ utils/
└─ tests/
   ├─ CMakeLists.txt
   └─ billing_calculator_tests.cpp
```
