
mkdir build
cd build 
rm -rf *
cmake ..
make
cp libfeaturesql.so ../
cd ..
