cách build dự án
lần đầu 

cd BienSoProject
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j4

các lần sau

cd build
make -j4
