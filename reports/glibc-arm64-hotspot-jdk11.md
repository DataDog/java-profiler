---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:34:54 EST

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
| CPU Cores (start) | 41 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 106 |
| Sample Rate | 1.77/sec |
| Health Score | 111% |
| Threads | 9 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 7 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (4 unique values: 41-60 cores)</summary>

```
1796643043 41
1796643048 60
1796643053 60
1796643058 60
1796643063 43
1796643068 43
1796643073 43
1796643078 43
1796643083 43
1796643088 43
1796643093 43
1796643098 43
1796643103 43
1796643108 43
1796643113 43
1796643118 43
1796643123 47
1796643128 47
1796643133 47
1796643138 47
```
</details>

---

