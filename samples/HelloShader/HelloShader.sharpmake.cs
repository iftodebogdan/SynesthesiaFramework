using System.IO;
using Sharpmake;

[module: Sharpmake.Include(@"..\..\sharpmake\SynesthesiaFramework.sharpmake.cs")]
[module: Sharpmake.Include(@"..\..\sharpmake\SynesthesiaFrameworkTests.sharpmake.cs")]

namespace Synesthesia
{
    [Sharpmake.Generate]
    public class HelloShader : Application
    {
        public HelloShader() : base("HelloShader")
        {
            SourceFiles.Add(Path.Combine(Folders.Framework, @"src\platform\windows\Framework.rc"));
        }
    }

    [Sharpmake.Generate]
    public class HelloShaderSolution : CommonSolution
    {
        public HelloShaderSolution() : base("HelloShader")
        {
        }

        [Configure]
        public void ConfigureAll(Configuration conf, Target target)
        {
            conf.AddProject<HelloShader>(target);
            conf.AddProject<SynesthesiaFrameworkTests>(target);
            conf.SetStartupProject<HelloShader>();
        }

        [Sharpmake.Main]
        public static void SharpmakeMain(Arguments arguments)
        {
            Folders.Root = Folders.OfThisScript();
            arguments.Generate<HelloShaderSolution>();
        }
    }
}
