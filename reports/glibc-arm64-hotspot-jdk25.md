---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 13:13:51 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 8 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 42-64 cores)</summary>

```
1796839702 42
1796839707 42
1796839712 42
1796839717 42
1796839722 42
1796839727 42
1796839732 42
1796839737 42
1796839742 42
1796839747 42
1796839752 42
1796839757 42
1796839762 42
1796839767 42
1796839772 42
1796839777 42
1796839782 42
1796839787 64
1796839792 64
1796839797 64
```
</details>

---

