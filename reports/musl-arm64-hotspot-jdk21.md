---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 06:01:25 EST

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
| CPU Cores (start) | 28 |
| CPU Cores (end) | 32 |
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
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 28-32 cores)</summary>

```
1797936874 28
1797936879 28
1797936884 28
1797936889 28
1797936894 28
1797936899 28
1797936904 28
1797936909 28
1797936914 28
1797936919 28
1797936924 28
1797936929 28
1797936934 28
1797936939 28
1797936944 32
1797936949 32
1797936954 32
1797936959 32
1797936964 32
1797936969 32
```
</details>

---

