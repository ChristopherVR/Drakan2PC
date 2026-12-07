# Android touch and Vulkan checks

The Galaxy S25 Ultra presented the title and gameplay through Vulkan on its Adreno 830. The later layout and settings checks used the Android emulator at 1900 × 900, with SwiftShader running the same Vulkan renderer. These checks covered presentation and input without measuring phone frame rates.

On the emulator, The Ancients' Gates played the opening movie from New Game. Only Skip appeared over the movie. The title artwork filled the landscape display, and the menu used touch prompts.

An emulator test save opened Brekk's shop through the existing debug shop hook. Tapping the Iron Short Sword opened the purchase confirmation. Tapping No kept the balance at 646 gold. Tapping Yes changed it to 436 gold and added the sword to Equipment. A separate tap selected and equipped Rynn's Dagger through the inventory.

The signed local build includes the converted Order of the Flame pack. The public release checks the Android runtime, Vulkan link and launcher and packages the tools for building from a locally supplied disc.
