---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 09:09:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 7 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796997752 30
1796997757 30
1796997762 30
1796997767 30
1796997772 30
1796997777 30
1796997782 30
1796997787 30
1796997792 30
1796997797 30
1796997802 30
1796997807 30
1796997812 30
1796997817 30
1796997822 30
1796997827 30
1796997832 30
1796997837 30
1796997842 30
1796997848 30
```
</details>

---

