import numpy as np
import matplotlib.pyplot as plt

# LeNet-5 workload
FLOP = 833040
memory_traffic = 315632

# ZC706 hardware parameters
BW_peak = 4.264   # GB/s
P_peak = 19.2    # GFLOP/s (assumed)

# Compute Intensity
CI_lenet = FLOP / memory_traffic

# Ridge Point
CI_ridge = P_peak / BW_peak

# Roofline performance limit
P_lenet = min(P_peak, BW_peak * CI_lenet)

print(f"Compute Intensity: {CI_lenet:.4f} FLOP/Byte")
print(f"Ridge Point: {CI_ridge:.4f} FLOP/Byte")
print(f"Performance Limit: {P_lenet:.4f} GFLOP/s")



# Generate Compute Intensity values
CI = np.logspace(-1, 2, 1000)

# Calculate Roofline
P_memory = BW_peak * CI
P_roofline = np.minimum(P_memory, P_peak)

# Create figure
plt.figure(figsize=(10, 6))

# Plot Roofline
plt.loglog(CI, P_roofline,
           label="ZC706 Roofline",
           linewidth=2.5)

# Plot LeNet-5
plt.scatter(CI_lenet, P_lenet,
            color="red",
            s=80,
            zorder=5,
            label="LeNet-5 Limit")

# Plot Ridge Point
plt.scatter(CI_ridge, P_peak,
            color="black",
            s=50,
            zorder=5,
            label="Ridge Point")

# Configure chart
plt.xlabel("Compute Intensity (FLOP/Byte)")
plt.ylabel("Performance (GFLOP/s)")
plt.title("Roofline Model - LeNet-5 on ZC706")

plt.grid(True, which="both", linestyle="--", alpha=0.4)
plt.legend()
# Annotate LeNet-5
plt.annotate(
    f"LeNet-5\n({CI_lenet:.2f}, {P_lenet:.2f})",
    xy=(CI_lenet, P_lenet),
    xytext=(-75, -35),
    textcoords="offset points",
    arrowprops=dict(arrowstyle="->"),
    fontsize=10
)

# Annotate Ridge Point
plt.annotate(
    f"Ridge Point\n({CI_ridge:.2f}, {P_peak:.2f})",
    xy=(CI_ridge, P_peak),
    xytext=(20, -40),
    textcoords="offset points",
    arrowprops=dict(arrowstyle="->"),
    fontsize=10
)

# Label Roofline regions
plt.text(0.5, 0.55, "Memory-bound",
         ha="center", fontsize=11)

plt.text(20, 0.55, "Compute-bound",
         ha="center", fontsize=11)

# Ridge Point boundary
plt.axvline(CI_ridge, color="gray",
            linestyle="--", alpha=0.5)
plt.tight_layout()

# Save and display chart
plt.savefig("roofline_lenet5.png", dpi=300)
plt.show()
