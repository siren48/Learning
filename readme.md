cách build dự án
lần đầu 
moi lan sua code
cd C:\Users\PC\Documents\Learning
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="C:/Users/PC/vcpkg/scripts/buildsystems/vcpkg.cmake"

tu lan sau 
cmake --build build --config Release
.\build\Release\Bienso_app.exe
