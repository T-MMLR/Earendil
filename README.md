# Project structure :
- /out/ : output binaries and install logic, ignored by .gitignore
- /core/ : main application and core features
- /core/src/ : private header and cpp files
- /core/include/ : public headers to distribute for plugin makers
- /plugins/ : plugins root
- /plugin/<plugin name>/ : specific plugin root

See : https://github.com/nuclex-shared/build-system/blob/b603ba603037d8156cab03a7b3202460abdf0680/cmake/cplusplus.cmake
See : https://developer.unigine.com/docs/latest/code/cpp/plugins/


/*
Unreal Code :

FDefaultModuleImpl : does nothing
FDefaultGameModuleImpl : overrides IsGameModule to return true

#if IS_MONOLITHIC

	// If we're linking monolithically we assume all modules are linked in with the main binary.
	#define IMPLEMENT_MODULE( ModuleImplClass, ModuleName ) \
		/** Global registrant object for this module when linked statically */ \
			static FStaticallyLinkedModuleRegistrant< ModuleImplClass > ModuleRegistrant##ModuleName(TEXT(#ModuleName)); \
			/* Forced reference to this function is added by the linker to check that each module uses IMPLEMENT_MODULE */ \
			extern "C" void IMPLEMENT_MODULE_##ModuleName() { } \
			PER_MODULE_BOILERPLATE_ANYLINK(ModuleImplClass, ModuleName)

#else

#define IMPLEMENT_MODULE( ModuleImplClass, ModuleName ) \
		\
		/**/ \
		/* InitializeModule function, called by module manager after this module's DLL has been loaded */ \
		/**/ \
		/* @return	Returns an instance of this module */ \
		/**/ \
		extern "C" DLLEXPORT IModuleInterface* InitializeModule() \
		{ \
			return new ModuleImplClass(); \
		} \
		/* Forced reference to this function is added by the linker to check that each module uses IMPLEMENT_MODULE */ \
		extern "C" void IMPLEMENT_MODULE_##ModuleName() { } \
		PER_MODULE_BOILERPLATE \
		PER_MODULE_BOILERPLATE_ANYLINK(ModuleImplClass, ModuleName)

#endif 

*/

ModularSystemManager::Get().RegisterService(new MyModularService())

class MyModularService : public IModularService<MyModularService, IMyModularProvider>


class IMyModularProvider

class IModularService<ConcreteClass, ProviderClass>
{

private:
	ProviderClass *PIMPL;
}

READ : https://github.com/n-c0d3r/NRE

Ideas for math library :
- Swizzle (with OpenGL style 0 swizzle)
- Builder pattern for transform matrices .translate(<...>).rotate(<...>)
- Literal operators for radians