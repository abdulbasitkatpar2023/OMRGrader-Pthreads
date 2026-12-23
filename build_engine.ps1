# Run this in MSYS2 UCRT64 terminal, from the project root:
# g++ -std=c++17 src/main.cpp -o omrgrader.exe -pthread $(pkg-config --cflags --libs opencv5)
# If building from Windows PowerShell, use the known working command:
# g++ -std=c++17 -IC:/msys64/ucrt64/include/opencv5 src/main.cpp -o omrgrader.exe -pthread -LC:/msys64/ucrt64/lib -lopencv_core -lopencv_imgproc -lopencv_imgcodecs
