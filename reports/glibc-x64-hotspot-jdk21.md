---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 06:34:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 7 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (2 unique values: 60-69 cores)</summary>

```
1796643078 60
1796643083 60
1796643088 60
1796643093 60
1796643098 60
1796643103 60
1796643108 60
1796643113 60
1796643118 60
1796643123 60
1796643128 60
1796643133 60
1796643138 60
1796643143 69
1796643148 69
1796643153 69
1796643158 69
1796643163 69
1796643168 69
1796643173 69
```
</details>

---

