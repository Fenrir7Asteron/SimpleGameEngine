echo off
set arg1=%1
for %%f in (%arg1%\*.slang) do (
    echo Compiling %%f...
    slangc.exe "%%f" -target spirv -profile spirv_1_4 -emit-spirv-directly -fvk-use-entrypoint-name -entry vertMain -entry fragMain -o "%arg1%\%%~nf.spv"
)