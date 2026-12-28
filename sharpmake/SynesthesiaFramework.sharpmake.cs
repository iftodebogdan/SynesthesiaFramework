using System.IO;
using System.Linq;
using Sharpmake;

[module: Sharpmake.Include(@"..\external\Synesthesia3D\sharpmake\Synesthesia3D.sharpmake.cs")]

namespace Synesthesia
{
    public static partial class Folders
    {
        public static readonly string Framework = Path.GetDirectoryName(OfThisScript());
    }

    [Sharpmake.Export]
    public class SDL3 : ExternalLibrary
    {
        public override void ConfigureAll(Configuration conf, Target target)
        {
            string sdl = Path.Combine(Folders.Framework, @"external\SDL3");
            conf.IncludePaths.Add(Path.Combine(sdl, "include"));
            conf.LibraryPaths.Add(Path.Combine(sdl, @"lib\x64"));
            conf.LibraryFiles.Add("SDL3_x64");
            conf.TargetCopyFiles.Add(Path.Combine(sdl, @"bin\x64\SDL3_x64.dll"));
        }
    }

    [Sharpmake.Generate]
    public class ImGui : CommonProject
    {
        public ImGui() : base("ImGui", Path.Combine(Folders.Framework, @"external\imgui"))
        {
            AdditionalSourceRootPaths.Add(Path.Combine(Folders.Framework, @"external\imgui\include"));
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);
            conf.Output = Configuration.OutputType.Lib;
            conf.SolutionFolder = "3rd Party";
            OptimizeWholeProgram(conf, target);
            conf.Options.Add(Options.Vc.General.CharacterSet.Unicode);
            conf.Options.Add(Options.Vc.General.TreatWarningsAsErrors.Disable);
            conf.AdditionalCompilerOptions.Add("/sdl");
            conf.IncludePaths.Add(Path.Combine(Folders.Framework, @"external\imgui\include"));
        }
    }

    // Built without whole program optimization, which made linking an application take minutes
    [Sharpmake.Generate]
    public class SynesthesiaFramework : CommonProject
    {
        public SynesthesiaFramework() : base("SynesthesiaFramework", Folders.Framework)
        {
            AdditionalSourceRootPaths.Add(Path.Combine(Folders.Framework, "include"));
            SourceFilesExcludeRegex.Add(@"\\Framework\.rc$"); // for applications without an icon of their own
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);
            conf.Output = Configuration.OutputType.Lib;
            conf.SolutionFolder = "Synesthesia";
            AddPrecompiledHeader(conf);
            conf.Defines.Add("_CONFIGURATION=\"[target.Optimization]\"");

            conf.IncludePaths.Add(Path.Combine(Folders.Framework, "include"));
            conf.IncludePaths.Add(Path.Combine(Folders.Framework, "shaders"));
            conf.IncludePrivatePaths.Add(Path.Combine(Folders.Framework, "src"));
            conf.AddPublicDependency<Synesthesia3D>(target);
            conf.AddPublicDependency<ImGui>(target);
            conf.AddPrivateDependency<SDL3>(target);
        }
    }

    // An application built on the framework: sources in "src" and shaders in "shaders", next to its script
    public abstract class Application : CommonProject
    {
        private static readonly string ShaderCompiler = Path.Combine(Folders.Synesthesia3D, @"external\d3d9\bin\x64\fxc.exe");
        private static readonly string FrameworkShaders = Path.Combine(Folders.Framework, "shaders");
        private static readonly string ApplicationShaders = Path.Combine(Folders.Root, "shaders");
        private static readonly string[] ShaderIncludes = new[] { ApplicationShaders, FrameworkShaders }
            .SelectMany(folder => Directory.GetFiles(folder, "*.hlsli", SearchOption.AllDirectories)).ToArray();

        protected Application(string name) : base(name, Folders.Root)
        {
            AdditionalSourceRootPaths.Add(ApplicationShaders);
            AdditionalSourceRootPaths.Add(FrameworkShaders);
            SourceFilesExtensions.Add(".hlsl", ".hlsli", ".rc");
        }

        public override void ConfigureAll(Configuration conf, Target target)
        {
            base.ConfigureAll(conf, target);
            conf.Output = Configuration.OutputType.Exe;
            conf.TargetFileSuffix = "_[target.Optimization]";
            conf.SolutionFolder = "App";
            conf.IncludePrivatePaths.Add("[project.SourceRootPath]");
            conf.IncludePrivatePaths.Add(ApplicationShaders);
            conf.AddPrivateDependency<SynesthesiaFramework>(target);

            conf.CustomProperties.Add("LocalDebuggerWorkingDirectory", Folders.Run);
            AddShaders(conf, ApplicationShaders);
            AddShaders(conf, FrameworkShaders);
        }

        // The application compiles its shaders when it starts. The build does it too, to find errors early.
        private static void AddShaders(Configuration conf, string folder)
        {
            string[] shaders = Directory.GetFiles(folder, "*.hlsl", SearchOption.AllDirectories);
            string[] includes = Directory.GetFiles(folder, "*.hlsli", SearchOption.AllDirectories);

            foreach (string shader in shaders)
            {
                string listing = Path.Combine(Folders.Build, @"obj\shaders", Path.GetFileNameWithoutExtension(shader));
                string options = $"/O3 /D HLSL /I \"{FrameworkShaders}\" /nologo \"{shader}\" >nul";

                var step = new BuildStep("Compiling shader " + Path.GetFileName(shader), shader);
                step.Run(ShaderCompiler, $"/T vs_3_0 /E vsmain /D VERTEX /Fc \"{listing}.vsasm\" {options}");
                step.Run(ShaderCompiler, $"/T ps_3_0 /E psmain /D PIXEL /Fc \"{listing}.psasm\" {options}");
                step.Outputs.Add(listing + ".vsasm");
                step.Outputs.Add(listing + ".psasm");
                step.CopyInputTo(GetRunFolder(folder, shader));
                step.AdditionalInputs.AddRange(ShaderIncludes);
                conf.CustomFileBuildSteps.Add(step);
            }

            foreach (string include in includes)
            {
                var step = new BuildStep("Copying shader " + Path.GetFileName(include), include);
                step.CopyInputTo(GetRunFolder(folder, include));
                conf.CustomFileBuildSteps.Add(step);
            }
        }

        private static string GetRunFolder(string folder, string shader)
        {
            return Path.GetFullPath(Path.Combine(Folders.Run, "shaders", Path.GetRelativePath(folder, Path.GetDirectoryName(shader))));
        }
    }
}
