use clap::Parser;
use std::path::{Path, PathBuf};

/// Ruby CodeEdit - GPUI Subprocess for Shaders, Scripts, and Protobuf Specs
#[derive(Parser, Debug)]
#[command(author = "Quantum Creeper / Aevora Labs", version = "1.0.0", about = "Sub-50ms text editor subprocess for RubyNeo")]
struct Args {
    /// Path to the file to open
    #[arg(short, long)]
    file: Option<PathBuf>,

    /// Project root path
    #[arg(short, long, default_value = ".")]
    project: PathBuf,

    /// Target line number
    #[arg(short, long, default_value_t = 1)]
    line: usize,

    /// Target column number
    #[arg(short, long, default_value_t = 1)]
    column: usize,
}

fn discover_sister_files(target: &Path) -> Vec<PathBuf> {
    let mut sisters = Vec::new();
    if let Some(parent) = target.parent() {
        if let Ok(entries) = std::fs::read_dir(parent) {
            for entry in entries.flatten() {
                let path = entry.path();
                if path.is_file() {
                    if let Some(ext) = path.extension().and_then(|s| s.to_str()) {
                        match ext {
                            "lua" | "vert" | "frag" | "glsl" | "proto" | "json" | "toml" | "vld" => {
                                sisters.push(path);
                            }
                            _ => {}
                        }
                    }
                }
            }
        }
    }
    sisters
}

fn main() {
    let args = Args::parse();
    println!("[Ruby CodeEdit] Starting GPUI subprocess...");
    println!("[Ruby CodeEdit] Project root: {:?}", args.project);

    if let Some(ref file_path) = args.file {
        println!("[Ruby CodeEdit] Opening file: {:?} at {}:{}", file_path, args.line, args.column);
        let sisters = discover_sister_files(file_path);
        println!("[Ruby CodeEdit] Discovered {} sister files:", sisters.len());
        for (i, sister) in sisters.iter().enumerate() {
            println!("  [{}] {:?}", i + 1, sister.file_name().unwrap_or_default());
        }
    } else {
        println!("[Ruby CodeEdit] Opened with empty buffer.");
    }
}
