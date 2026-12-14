---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 12:10:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 148 |
| Sample Rate | 2.47/sec |
| Health Score | 154% |
| Threads | 12 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 11 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 69-96 cores)</summary>

```
1797267985 69
1797267990 69
1797267995 69
1797268000 69
1797268005 91
1797268010 91
1797268015 91
1797268020 91
1797268025 91
1797268030 91
1797268035 91
1797268040 91
1797268045 91
1797268050 91
1797268055 96
1797268060 96
1797268065 96
1797268070 96
1797268075 96
1797268080 96
```
</details>

---

