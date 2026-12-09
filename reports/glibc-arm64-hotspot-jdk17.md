---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 13:15:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 11 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 59-64 cores)</summary>

```
1796839792 62
1796839797 64
1796839802 64
1796839807 64
1796839812 64
1796839817 64
1796839822 64
1796839827 64
1796839832 64
1796839837 64
1796839842 64
1796839847 64
1796839852 64
1796839857 64
1796839862 64
1796839867 64
1796839872 64
1796839877 64
1796839882 64
1796839887 64
```
</details>

---

