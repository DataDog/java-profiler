---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 01:17:22 EST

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
| CPU Cores (start) | 18 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 107 |
| Sample Rate | 1.78/sec |
| Health Score | 111% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 38 |
| Sample Rate | 0.63/sec |
| Health Score | 39% |
| Threads | 9 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (2 unique values: 18-30 cores)</summary>

```
1797488028 18
1797488033 18
1797488038 18
1797488043 18
1797488048 18
1797488053 18
1797488058 18
1797488063 18
1797488068 18
1797488073 18
1797488078 18
1797488083 18
1797488088 18
1797488093 18
1797488098 18
1797488103 18
1797488108 18
1797488113 18
1797488118 30
1797488123 30
```
</details>

---

