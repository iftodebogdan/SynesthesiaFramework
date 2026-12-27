#pragma once

#include <assert.h>
#include <string>
#include <typeinfo>
#include <vector>

namespace SynesthesiaFramework
{
    class ArtistParameter
    {
        typedef bool (*DropdownFncPtr)(void*, int, const char**);

    public:
        ArtistParameter(
            const char* const name,
            const char* const desc,
            const char* const category,
            void* const param,
            void* const param2,
            const float step,
            const unsigned long long typeHash,
            const float defaultValue);

        ~ArtistParameter();

        enum ArtistParameterDataType
        {
            APDT_FLOAT = 0,
            APDT_INT,
            //APDT_UINT,
            APDT_BOOL,
            APDT_GPU_FLOAT,
            APDT_DROPDOWN,
            APDT_MAX,
            APDT_NOT_SUPPORTED
        };

                const std::string       GetName() const { return m_szName; };
                const std::string       GetDescription() const { return m_szDesc; }
                const std::string       GetCategoryName() const { return m_szCategory; }
        const ArtistParameterDataType   GetDataType() const;
                const bool              IsDataType(const ArtistParameterDataType type) const;
                    float&              GetParameterAsFloat() const { assert(IsDataType(APDT_FLOAT) || IsDataType(APDT_GPU_FLOAT)); return *(float*)m_pParam; }
                    int&                GetParameterAsInt() const { assert(IsDataType(APDT_INT)); return *(int*)m_pParam; }
        //        unsigned int&           GetParameterAsUInt() const { assert(IsDataType(APDT_UINT)); return *(unsigned int*)m_pParam; }
                    bool&               GetParameterAsBool() const { assert(IsDataType(APDT_BOOL)); return *(bool*)m_pParam; }
                DropdownFncPtr          GetParameterAsDropdownFncPtr() const { assert(IsDataType(APDT_DROPDOWN)); return (DropdownFncPtr)m_pParam; }
                    int&                GetDropdownIndex() { assert(IsDataType(APDT_DROPDOWN)); return *(int*)m_pParam2; }

                    float               GetStepValue() const { return m_fStepValue; }
                    float               GetDefaultValue() const { return m_fDefaultValue; }

        static ArtistParameter* const   GetParameterByIdx(const unsigned int idx);
        static const unsigned long long GetDropdownTypeHash();
        static const unsigned int       GetParameterCount() { return (unsigned int)GetParameterList().size(); }

    protected:
        std::string m_szName;
        std::string m_szDesc;
        std::string m_szCategory;
        void* m_pParam;
        void* m_pParam2;
        float m_fStepValue;
        unsigned long long m_nTypeHash;
        float m_fDefaultValue;

        // These are function-local statics, so that they are ready to use no matter in what order
        // the parameter objects of the application and the framework get constructed
        static std::vector<ArtistParameter*>&   GetParameterList();
        static const unsigned long long*        GetTypeHashes();
    };
}

#define SYN_CONCAT2(x, y) x##y
#define SYN_CONCAT(x, y) SYN_CONCAT2(x, y)
#define SYN_UNIQUE_NAME SYN_CONCAT(ArtistParam, __COUNTER__)

// For source files only: in a header, every file that includes it would create the parameter again
#define SYN_DEFINE_ARTIST_PARAMETER(Name, Desc, Category, Param, StepVal, DefaultVal) SynesthesiaFramework::ArtistParameter SYN_UNIQUE_NAME (Name, Desc, Category, & Param, nullptr, StepVal, typeid(Param).hash_code(), DefaultVal)
#define SYN_DEFINE_ARTIST_BOOLPARAM(Name, Desc, Category, Param, DefaultVal) SYN_DEFINE_ARTIST_PARAMETER(Name, Desc, Category, Param, 1.f, DefaultVal)
#define SYN_DEFINE_ARTIST_DROPDOWN(Name, Desc, Category, ItemList, SelectedItemIdx) SynesthesiaFramework::ArtistParameter SYN_UNIQUE_NAME (Name, Desc, Category, & ItemList, & SelectedItemIdx, 0.f, SynesthesiaFramework::ArtistParameter::GetDropdownTypeHash(), 0.f)
