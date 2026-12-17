---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 10:07:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 9 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 8 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797519785 32
1797519790 32
1797519795 32
1797519800 32
1797519805 32
1797519810 32
1797519815 32
1797519820 32
1797519825 32
1797519830 32
1797519835 32
1797519840 32
1797519845 32
1797519850 32
1797519855 32
1797519860 32
1797519865 32
1797519870 32
1797519875 32
1797519880 32
```
</details>

---

