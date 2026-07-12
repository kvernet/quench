#!/usr/bin/env python3
"""
Generate plots for quench benchmarking results.

Usage:
    # Plot a specific density
    python analysis.py --p 15
    
    # Plot all densities
    python analysis.py --all
    
    # Plot specific files (auto-detects p from filename)
    python analysis.py --stats benchmark_results_p50.csv --raw benchmark_raw_p50.csv
    
    # Plot specific files with custom output dir
    python analysis.py --stats benchmark_results_p50.csv --raw benchmark_raw_p50.csv --output figures/

This reads benchmark_results_p{XX}.csv and benchmark_raw_p{XX}.csv
and generates all plots with appropriate labels.
"""

import pandas as pd
import matplotlib.pyplot as plt
import os
import argparse
import re
from pathlib import Path

# === Configuration ===
plt.style.use('seaborn-v0_8-whitegrid')
FIG_SIZE = (10, 6)
DPI = 150

# Color palette
COLORS = {
    'greedy': '#e74c3c',
    'sa': '#3498db',
    'win': '#2ecc71',
    'loss': '#e74c3c',
}

# Density labels
DENSITY_LABELS = {
    15: 'p=0.15 (sparse)',
    25: 'p=0.25 (moderate)',
    50: 'p=0.50 (dense)',
    75: 'p=0.75 (very dense)',
}

# === Helper Functions ===

def extract_p_from_filename(filename):
    """Extract density value from filename like benchmark_results_p50.csv."""
    match = re.search(r'_p(\d+)\.csv$', filename)
    if match:
        return int(match.group(1))
    return None

def find_files(p_value=None):
    """Find CSV files for a given density or all densities."""
    if p_value is not None:
        stats_file = f'benchmark_results_p{p_value}.csv'
        raw_file = f'benchmark_raw_p{p_value}.csv'
        if os.path.exists(stats_file) and os.path.exists(raw_file):
            return {p_value: (stats_file, raw_file)}
        else:
            print(f"Warning: Files for p={p_value} not found")
            return {}
    
    # Find all densities
    files = {}
    for f in os.listdir('.'):
        if f.startswith('benchmark_results_p') and f.endswith('.csv'):
            # Extract p value
            p_str = f.replace('benchmark_results_p', '').replace('.csv', '')
            try:
                p_val = int(p_str)
                raw_file = f'benchmark_raw_p{p_val}.csv'
                if os.path.exists(raw_file):
                    files[p_val] = (f, raw_file)
            except ValueError:
                continue
    return files

def read_data(stats_file, raw_file):
    """Read both CSV files with proper delimiter."""
    df = pd.read_csv(stats_file, sep=',')
    df_raw = pd.read_csv(raw_file, sep=',')
    return df, df_raw

def ensure_output_dir(output_dir):
    """Create output directory if it doesn't exist."""
    if output_dir:
        Path(output_dir).mkdir(parents=True, exist_ok=True)

def get_filename(base, p_value, output_dir, suffix='png'):
    """Generate filename with density and output directory."""
    filename = f"{base}_p{p_value}.{suffix}"
    if output_dir:
        return os.path.join(output_dir, filename)
    return filename

def density_label(p_value):
    """Get human-readable density label."""
    return DENSITY_LABELS.get(p_value, f'p={p_value/100:.2f}')

# === Plot Functions ===

def create_performance_comparison(df, p_value, output_dir=None):
    """Create performance comparison plot with confidence intervals."""
    fig, ax = plt.subplots(figsize=FIG_SIZE)
    
    for solver in ['greedy', 'sa']:
        data = df[df['solver'] == solver]
        ax.plot(data['graph_size'], data['mean'], 
                marker='o', linewidth=2, 
                color=COLORS[solver], label=solver.capitalize())
        ax.fill_between(data['graph_size'], 
                        data['ci_lower'], data['ci_upper'], 
                        alpha=0.2, color=COLORS[solver])
    
    ax.set_xlabel('Graph Size (n)')
    ax.set_ylabel('Mean Cut Value')
    ax.set_title(f'Max-Cut Performance: Greedy vs SA ({density_label(p_value)})')
    ax.legend()
    ax.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig(get_filename('performance_comparison', p_value, output_dir), dpi=DPI)
    plt.close()
    print(f"  Saved: performance_comparison_p{p_value}.png")

def create_gap_plot(df, p_value, output_dir=None):
    """Create performance gap bar chart."""
    fig, ax = plt.subplots(figsize=FIG_SIZE)
    
    pivot = df.pivot(index='graph_size', columns='solver', 
                     values=['mean', 'ci_lower', 'ci_upper'])
    gap = (pivot['mean']['sa'] - pivot['mean']['greedy']) / pivot['mean']['greedy'] * 100
    gap_error = (pivot['ci_upper']['sa'] - pivot['ci_lower']['sa']) / pivot['mean']['greedy'] * 100
    
    colors = [COLORS['win'] if g > 0 else COLORS['loss'] for g in gap]
    ax.bar(pivot.index, gap, yerr=gap_error, capsize=5, color=colors, edgecolor='black')
    ax.axhline(y=0, color='black', linestyle='--', linewidth=1)
    ax.set_xlabel('Graph Size (n)')
    ax.set_ylabel('SA - Greedy Gap (%)')
    ax.set_title(f'SA vs Greedy Performance Gap ({density_label(p_value)})')
    ax.grid(True, alpha=0.3, axis='y')
    
    # Add value labels on bars
    for i, (g, err) in enumerate(zip(gap, gap_error)):
        if abs(g) > 0.5:  # Only label significant gaps
            label = f'+{g:.1f}%' if g > 0 else f'{g:.1f}%'
            y_pos = g + err + 0.5 if g > 0 else g - err - 2
            ax.text(pivot.index[i], y_pos, label, 
                   ha='center', va='bottom' if g > 0 else 'top', fontsize=9)
    
    plt.tight_layout()
    plt.savefig(get_filename('performance_gap', p_value, output_dir), dpi=DPI)
    plt.close()
    print(f"  Saved: performance_gap_p{p_value}.png")

def create_runtime_plot(df, p_value, output_dir=None):
    """Create runtime scaling plot."""
    fig, ax = plt.subplots(figsize=FIG_SIZE)
    
    for solver in ['greedy', 'sa']:
        data = df[df['solver'] == solver]
        ax.plot(data['graph_size'], data['time_ms_mean'], 
                marker='o', linewidth=2, 
                color=COLORS[solver], label=solver.capitalize())
        ax.fill_between(data['graph_size'], 
                        data['time_ms_mean'] - data['time_ms_std_dev'],
                        data['time_ms_mean'] + data['time_ms_std_dev'], 
                        alpha=0.2, color=COLORS[solver])
    
    ax.set_xlabel('Graph Size (n)')
    ax.set_ylabel('Runtime (ms)')
    ax.set_title(f'Runtime Scaling: Greedy vs SA ({density_label(p_value)})')
    ax.legend()
    ax.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig(get_filename('runtime_scaling', p_value, output_dir), dpi=DPI)
    plt.close()
    print(f"  Saved: runtime_scaling_p{p_value}.png")

def create_sa_variability_plot(df, p_value, output_dir=None):
    """Create SA variability plot."""
    fig, ax = plt.subplots(figsize=FIG_SIZE)
    
    sa_data = df[df['solver'] == 'sa']
    ax.errorbar(sa_data['graph_size'], sa_data['mean'], 
                yerr=sa_data['std_dev'], 
                marker='o', capsize=5, linewidth=2, color=COLORS['sa'])
    
    ax.set_xlabel('Graph Size (n)')
    ax.set_ylabel('SA Cut Value (mean ± std dev)')
    ax.set_title(f'SA Variability by Graph Size ({density_label(p_value)})')
    ax.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig(get_filename('sa_variability', p_value, output_dir), dpi=DPI)
    plt.close()
    print(f"  Saved: sa_variability_p{p_value}.png")

def create_summary_plot(df, p_value, output_dir=None):
    """Create combined summary plot (performance + gap)."""
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(14, 6))
    
    # --- Left plot: Performance ---
    for solver in ['greedy', 'sa']:
        data = df[df['solver'] == solver]
        ax1.plot(data['graph_size'], data['mean'], 
                 marker='o', linewidth=2, 
                 color=COLORS[solver], label=solver.capitalize())
        ax1.fill_between(data['graph_size'], 
                         data['ci_lower'], data['ci_upper'], 
                         alpha=0.2, color=COLORS[solver])
    
    ax1.set_xlabel('Graph Size (n)')
    ax1.set_ylabel('Mean Cut Value')
    ax1.set_title(f'Performance ({density_label(p_value)})')
    ax1.legend()
    ax1.grid(True, alpha=0.3)
    
    # --- Right plot: Gap ---
    pivot = df.pivot(index='graph_size', columns='solver', 
                     values=['mean', 'ci_lower', 'ci_upper'])
    gap = (pivot['mean']['sa'] - pivot['mean']['greedy']) / pivot['mean']['greedy'] * 100
    gap_error = (pivot['ci_upper']['sa'] - pivot['ci_lower']['sa']) / pivot['mean']['greedy'] * 100
    
    colors = [COLORS['win'] if g > 0 else COLORS['loss'] for g in gap]
    ax2.bar(pivot.index, gap, yerr=gap_error, capsize=5, color=colors, edgecolor='black')
    ax2.axhline(y=0, color='black', linestyle='--', linewidth=1)
    ax2.set_xlabel('Graph Size (n)')
    ax2.set_ylabel('SA - Greedy Gap (%)')
    ax2.set_title(f'Performance Gap ({density_label(p_value)})')
    ax2.grid(True, alpha=0.3, axis='y')
    
    plt.tight_layout()
    plt.savefig(get_filename('summary_comparison', p_value, output_dir), dpi=DPI)
    plt.close()
    print(f"  Saved: summary_comparison_p{p_value}.png")

def create_raw_distribution(df_raw, p_value, output_dir=None):
    """Create histograms of raw SA cut values."""
    n_values = sorted(df_raw[df_raw['solver'] == 'sa']['graph_size'].unique())
    n_values = [n for n in n_values if n >= 25 and n % 5 == 0][:4]  # Show 4 interesting sizes
    
    if not n_values:
        n_values = [25, 30, 40, 50]
    
    # Create subplots for up to 4 sizes
    n_plots = min(len(n_values), 4)
    fig, axes = plt.subplots(1, n_plots, figsize=(n_plots * 4, 5))
    if n_plots == 1:
        axes = [axes]
    
    for idx, n in enumerate(n_values):
        ax = axes[idx]
        
        sa_n = df_raw[(df_raw['solver'] == 'sa') & (df_raw['graph_size'] == n)]
        greedy_n = df_raw[(df_raw['solver'] == 'greedy') & (df_raw['graph_size'] == n)]
        
        if len(sa_n) == 0:
            ax.text(0.5, 0.5, f'No data for n={n}', ha='center', va='center')
            continue
        
        # Histogram of SA runs
        ax.hist(sa_n['cut_value'], bins=min(10, len(sa_n)), 
                edgecolor='black', alpha=0.7, color=COLORS['sa'], label='SA runs')
        
        # Greedy is deterministic - vertical line
        if len(greedy_n) > 0:
            greedy_val = greedy_n['cut_value'].iloc[0]
            ax.axvline(greedy_val, color=COLORS['greedy'], linestyle='--', 
                       linewidth=2, label=f'Greedy: {greedy_val}')
        
        # Statistics
        mean_val = sa_n['cut_value'].mean()
        std_val = sa_n['cut_value'].std()
        
        ax.axvline(mean_val, color='darkblue', linestyle='-', 
                   linewidth=2, label=f'Mean: {mean_val:.1f}')
        ax.axvline(mean_val - std_val, color='darkblue', linestyle=':', 
                   linewidth=1, alpha=0.5)
        ax.axvline(mean_val + std_val, color='darkblue', linestyle=':', 
                   linewidth=1, alpha=0.5, label=f'±1σ')
        
        ax.set_xlabel('Cut Value')
        ax.set_ylabel('Frequency')
        ax.set_title(f'n={n}')
        ax.legend(fontsize=8)
        ax.grid(True, alpha=0.3)
    
    plt.suptitle(f'SA Cut Value Distribution ({density_label(p_value)})', fontsize=14)
    plt.tight_layout()
    plt.savefig(get_filename('sa_distribution', p_value, output_dir), dpi=DPI)
    plt.close()
    print(f"  Saved: sa_distribution_p{p_value}.png")

def create_approx_ratio_plot(df, p_value, output_dir=None):
    """Create approximation ratio plot for small graphs."""
    sa_small = df[(df['solver'] == 'sa') & (df['graph_size'] <= 20)].copy()
    
    if len(sa_small) == 0:
        print(f"  Warning: No small graph data for p={p_value}")
        return
    
    fig, ax = plt.subplots(figsize=(8, 5))
    
    # Approximation ratio = beat_baseline_rate (1 = optimal found)
    sa_ratio = sa_small['beat_baseline_rate'] * 100
    
    ax.bar(sa_small['graph_size'].astype(str), sa_ratio, 
           color=COLORS['sa'], edgecolor='black')
    ax.axhline(y=100, color='green', linestyle='--', linewidth=2, label='Optimal (100%)')
    
    ax.set_xlabel('Graph Size (n)')
    ax.set_ylabel('SA Approximation Ratio (%)')
    ax.set_title(f'SA Approximation Ratio vs Optimal ({density_label(p_value)}, n ≤ 20)')
    ax.legend()
    ax.grid(True, alpha=0.3, axis='y')
    ax.set_ylim(0, 105)
    
    plt.tight_layout()
    plt.savefig(get_filename('approx_ratio', p_value, output_dir), dpi=DPI)
    plt.close()
    print(f"  Saved: approx_ratio_p{p_value}.png")

def create_gap_comparison_plot(all_dfs, output_dir=None):
    """Create comparison of gaps across all densities."""
    fig, ax = plt.subplots(figsize=(10, 6))
    
    # Color map for densities
    density_colors = {
        15: '#3498db',  # blue
        25: '#2ecc71',  # green
        50: '#e67e22',  # orange
        75: '#e74c3c',  # red
    }
    
    for p_value, df in sorted(all_dfs.items()):
        pivot = df.pivot(index='graph_size', columns='solver', values='mean')
        gap = (pivot['sa'] - pivot['greedy']) / pivot['greedy'] * 100
        ax.plot(pivot.index, gap, marker='o', linewidth=2, 
                color=density_colors.get(p_value, 'gray'), 
                label=density_label(p_value))
    
    ax.axhline(y=0, color='black', linestyle='--', linewidth=1)
    ax.set_xlabel('Graph Size (n)')
    ax.set_ylabel('SA - Greedy Gap (%)')
    ax.set_title('SA vs Greedy Across All Densities')
    ax.legend()
    ax.grid(True, alpha=0.3)
    
    plt.tight_layout()
    filename = 'gap_comparison_all_densities.png'
    if output_dir:
        filename = os.path.join(output_dir, filename)
    plt.savefig(filename, dpi=DPI)
    plt.close()
    print(f"  Saved: gap_comparison_all_densities.png")

def create_density_summary(all_dfs, output_dir=None):
    """Create a 2x2 summary grid showing all densities."""
    fig, axes = plt.subplots(2, 2, figsize=(14, 12))
    axes = axes.flatten()
    
    sorted_pairs = sorted(all_dfs.items())
    
    for idx, (p_value, df) in enumerate(sorted_pairs):
        if idx >= 4:
            break
        ax = axes[idx]
        
        pivot = df.pivot(index='graph_size', columns='solver', values='mean')
        gap = (pivot['sa'] - pivot['greedy']) / pivot['greedy'] * 100
        
        ax.plot(pivot.index, gap, marker='o', linewidth=2, 
                color='#2c3e50', label='SA - Greedy')
        ax.axhline(y=0, color='black', linestyle='--', linewidth=1)
        ax.set_xlabel('Graph Size (n)')
        ax.set_ylabel('Gap (%)')
        ax.set_title(f'{density_label(p_value)}')
        ax.grid(True, alpha=0.3)
        ax.set_ylim(-15, 20)
    
    # Hide any unused subplots
    for idx in range(len(sorted_pairs), 4):
        axes[idx].set_visible(False)
    
    plt.suptitle('Performance Gap Across Densities', fontsize=16)
    plt.tight_layout()
    filename = 'density_summary_grid.png'
    if output_dir:
        filename = os.path.join(output_dir, filename)
    plt.savefig(filename, dpi=DPI)
    plt.close()
    print(f"  Saved: density_summary_grid.png")

# === Main ===

def process_density(p_value, stats_file, raw_file, output_dir=None):
    """Process a single density and generate all plots."""
    print(f"\n--- Processing p={p_value} ---")
    
    df, df_raw = read_data(stats_file, raw_file)
    
    create_performance_comparison(df, p_value, output_dir)
    create_gap_plot(df, p_value, output_dir)
    create_runtime_plot(df, p_value, output_dir)
    create_sa_variability_plot(df, p_value, output_dir)
    create_summary_plot(df, p_value, output_dir)
    create_raw_distribution(df_raw, p_value, output_dir)
    create_approx_ratio_plot(df, p_value, output_dir)
    
    return df

def main():
    parser = argparse.ArgumentParser(
        description='Generate plots for quench benchmarking results.',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python analysis.py --p 15           # Plot p=0.15 only
  python analysis.py --all            # Plot all found densities
  python analysis.py --all --output plots/  # Save to plots/ directory
  python analysis.py --stats benchmark_results_p50.csv --raw benchmark_raw_p50.csv
        """
    )
    
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument('--p', type=int, metavar='N',
                       help='Process a specific density (e.g., 15 for p=0.15)')
    group.add_argument('--all', action='store_true',
                       help='Process all found densities')
    group.add_argument('--stats', type=str,
                       help='Stats CSV file (requires --raw)')
    
    parser.add_argument('--raw', type=str,
                        help='Raw CSV file (required with --stats)')
    parser.add_argument('--output', type=str, default=None,
                        help='Output directory for plots (default: current directory)')
    
    args = parser.parse_args()
    
    print("\n" + "="*60)
    print("quench — Analysis Plot Generator")
    print("="*60 + "\n")
    
    # Ensure output directory exists
    ensure_output_dir(args.output)
    
    all_dfs = {}
    
    if args.stats and args.raw:
        # Direct file mode — extract p from filename
        p_value = extract_p_from_filename(args.stats)
        if p_value is None:
            p_value = extract_p_from_filename(args.raw)
        
        if p_value is None:
            print("Warning: Could not extract density from filename. Defaulting to p=0.")
            p_value = 0
        
        print(f"Reading: {args.stats} and {args.raw}")
        print(f"Detected density: p={p_value}")
        
        df = process_density(p_value, args.stats, args.raw, args.output)
        all_dfs[p_value] = df
        
    elif args.p is not None:
        # Single density mode
        stats_file = f'benchmark_results_p{args.p}.csv'
        raw_file = f'benchmark_raw_p{args.p}.csv'
        
        if not os.path.exists(stats_file) or not os.path.exists(raw_file):
            print(f"Error: Files for p={args.p} not found.")
            print(f"  Expected: {stats_file} and {raw_file}")
            return 1
        
        df = process_density(args.p, stats_file, raw_file, args.output)
        all_dfs[args.p] = df
        
    elif args.all:
        # All densities mode
        files = find_files()
        if not files:
            print("Error: No density files found.")
            print("  Expected: benchmark_results_p{N}.csv and benchmark_raw_p{N}.csv")
            return 1
        
        print(f"Found densities: {sorted(files.keys())}")
        
        for p_value, (stats_file, raw_file) in sorted(files.items()):
            df = process_density(p_value, stats_file, raw_file, args.output)
            all_dfs[p_value] = df
        
        # Create comparison plots if we have multiple densities
        if len(all_dfs) >= 2:
            print("\n--- Creating comparison plots ---")
            create_gap_comparison_plot(all_dfs, args.output)
            create_density_summary(all_dfs, args.output)
    
    print("\n" + "="*60)
    print("All plots generated successfully!")
    print("="*60 + "\n")
    
    # List generated files
    print("Generated files:")
    output_dir = args.output or '.'
    for f in sorted(os.listdir(output_dir)):
        if f.endswith('.png'):
            print(f"  - {f}")
    
    return 0

if __name__ == '__main__':
    exit(main())