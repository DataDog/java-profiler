---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 21:22:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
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
| Threads | 11 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796782767 30
1796782772 30
1796782777 30
1796782782 30
1796782787 30
1796782792 30
1796782797 30
1796782802 30
1796782807 30
1796782812 30
1796782817 30
1796782822 30
1796782827 30
1796782832 30
1796782837 30
1796782842 30
1796782847 30
1796782852 30
1796782857 30
1796782862 30
```
</details>

---

