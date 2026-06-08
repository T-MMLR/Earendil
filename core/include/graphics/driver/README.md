In this directory, you will find files related to graphics driver information and management.
This is not a mandatory feature of the project, but helps debugging and identify incompatibilities.
In the future, I would like :
- To store the driver version in the crash report
- To warn users if their driver version is outdated for the features that are requested
- To clear shaders caches on launch, for profiling in the worst case scenario
- To allow GPU (IGraphicsDevice) selection based on driver version (to avoid selecting a GPU with a known incompatible driver)

Unreal wraps driver versions in FDriverVersion structs (GenericPlatformDriver.h) :
- TArray<uint32>
- Can be constructed from a string, using a unified format

Unreal wraps driver info in FGPUDriverInfo structs (GenericPlatformDriver.h) :
- Vendor ID
- Device description (full GPU name)
- Provider name (NVidia, Intel...)
- Internal driver version
- User friendly driver version
- Driver date
- Current RHI name
- ALL STORED AS STRING
- Methods to get a formatted driver version (based on vendor ID and their specific naming conventions) to a unified format
- Method to compare driver version to a FDriverVersion struct. Comparison is done with this unified format.

To choose a GPU adapater, the config file parses some optional values and stores them in a FDriverConfigEntryConstraints (GenericPlatformDriver.h) :
- TOptional<FString> RHINameConstraint (constraint support to a specific RHI)
- TOptional<FRegexPattern> AdapterNameRegexConstraint

Derived class FDriverDenyListEntry :
- Exclude drivers older/newer/equal than specific date
- Exclude drivers with greater/lower/equal/not equal FDriverVersion

Derived class FSuggestedDriverEntry :
- FString SuggestedDriverVersion (not optional)

Used in FGPUDriverHelper.
See usage in RHIDetectAndWarnOfBadDrivers.