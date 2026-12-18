---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 12:29:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 50 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 9 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (2 unique values: 50-52 cores)</summary>

```
1797614746 50
1797614751 50
1797614756 50
1797614761 50
1797614766 52
1797614771 52
1797614776 52
1797614781 52
1797614786 52
1797614791 52
1797614796 52
1797614801 52
1797614806 52
1797614811 52
1797614816 52
1797614821 52
1797614826 52
1797614831 52
1797614836 52
1797614841 52
```
</details>

---

