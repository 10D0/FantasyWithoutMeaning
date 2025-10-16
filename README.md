# About project
Creating game with its game engine on ***C*** with using ***SDL2***. with voxel 2d world. Inspired generally with games ***Noita***, ***Terraria***, ***Magica***.

Purpose is to learn ***C***, ***SDL2*** and ***ECS***, creating game is just occasion.

# Building
> [!CAUTION]
> Some commits from ***NOT `master`*** branch may be dangerous for `app.db` on vita (some builds launched on vita can't be deleted manually). 

> [!TIP]
> Just in case make backup of `app.db`.

Currently building is supports for linux and psvita.
Firstly, we need to make folders:
```sh
mkdir -p build/{build-linux,build-vita} 
```
## Building for linux:
```sh
cmake -B build-linux -S .. -DFORCE_LINUX_BUILD=ON --fresh
cd build-linux
make
```
For start game just run app:
```sh
./voxels
```
## Building for vita:
```sh
cmake -B build-vita -S .. -DFORCE_LINUX_BUILD=OFF --fresh
cd build-vita
make
```
In result it would create file ***voxels.vpk***. Just install this file on vita, bubble would appear on main screen