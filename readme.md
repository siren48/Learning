cách build dự án
lần đầu 

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release   # chỉ cần lần đầu hoặc khi sửa CMakeLists.txt
cmake --build build -j4                          # build
./build/Bienso_app     

tu lan sau 
cmake --build build -j4 && ./build/Bienso_app
