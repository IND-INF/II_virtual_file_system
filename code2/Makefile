GUI_CXXFLAGS = $(CXXFLAGS) -DUNICODE -D_UNICODE

GUI_OBJS = gui/App.o gui/MainWindow.o gui/FileSystemController.o \
           gui/dialogs/InputDialog.o vfs/PathUtils.o vfs/VFSNode.o \
		   vfs/FileTree.o vfs/SearchIndex.o vfs/FileSystem.o \
		   nary_tree/NaryTreeExceptions.o vfs_res.o

GUI_LDFLAGS = -municode -mwindows -lcomctl32 -lgdi32 -luser32 -lole32 -luxtheme -lshell32 -lcomdlg32

gui/dialogs/%.o: gui/dialogs/%.cpp
	$(CXX) $(GUI_CXXFLAGS) -MMD -MP -c $< -o $@
vfs_gui.exe: $(GUI_OBJS)
	$(CXX) $(GUI_CXXFLAGS) $^ -o $@ $(GUI_LDFLAGS)

gui/%.o: gui/%.cpp
	$(CXX) $(GUI_CXXFLAGS) -MMD -MP -c $< -o $@

vfs_res.o: gui/resources/vfs.rc gui/resources/vfs.manifest gui/resources/resource.h
	windres gui/resources/vfs.rc -O coff -o $@

-include $(GUI_OBJS:.o=.d)

clean:
	-del /Q *.o *.d *.exe 2>NUL
	-del /Q gui\*.o gui\*.d 2>NUL
	-del /Q gui\dialogs\*.o gui\dialogs\*.d 2>NUL
	-del /Q vfs\*.o vfs\*.d 2>NUL
	-del /Q containers\*.o containers\*.d 2>NUL
	-del /Q nary_tree\*.o nary_tree\*.d 2>NUL

.PHONY: all vfs vfs_gui clean

TEST_ONLY_OBJS   = containers/ContainersTest.o vfs/VFSTest.o vfs_tests.o

TEST_SHARED_OBJS = vfs/PathUtils.o vfs/VFSNode.o vfs/FileTree.o \
                   vfs/SearchIndex.o vfs/FileSystem.o \
                   nary_tree/NaryTreeExceptions.o

TEST_OBJS = $(TEST_ONLY_OBJS) $(TEST_SHARED_OBJS)

vfs_tests.exe: $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

tests: vfs_tests.exe
	.\vfs_tests.exe

clean-tests:
	-del /Q containers\ContainersTest.o containers\ContainersTest.d 2>NUL
	-del /Q vfs\VFSTest.o vfs\VFSTest.d 2>NUL
	-del /Q vfs_tests.o vfs_tests.d 2>NUL
	-del /Q vfs_tests.exe 2>NUL
	-rmdir /S /Q vfs_test_tmp 2>NUL

.PHONY: tests clean-tests

BENCH_OBJS = vfs/benchmark.o vfs_benchmark_main.o \
             vfs/PathUtils.o vfs/VFSNode.o vfs/FileTree.o \
             vfs/SearchIndex.o vfs/FileSystem.o \
             nary_tree/NaryTreeExceptions.o

vfs_benchmark.exe: $(BENCH_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

benchmark: vfs_benchmark.exe
	.\vfs_benchmark.exe

clean-benchmark:
	-del /Q vfs\benchmark.o vfs\benchmark.d 2>NUL
	-del /Q vfs_benchmark_main.o vfs_benchmark_main.d 2>NUL
	-del /Q vfs_benchmark.exe 2>NUL
	-del /Q vfs_bench_file.txt 2>NUL

.PHONY: benchmark clean-benchmark

CONSOLE_OBJS = vfs_console.o vfs/PathUtils.o vfs/VFSNode.o vfs/FileTree.o \
               vfs/SearchIndex.o vfs/FileSystem.o nary_tree/NaryTreeExceptions.o

vfs_console.exe: $(CONSOLE_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

console: vfs_console.exe
	.\vfs_console.exe

clean-console:
	-del /Q vfs_console.o vfs_console.d 2>NUL
	-del /Q vfs_console.exe 2>NUL

.PHONY: console clean-console