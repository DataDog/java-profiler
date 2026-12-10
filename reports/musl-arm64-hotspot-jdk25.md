---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 16:12:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 32 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1796936843 59
1796936849 59
1796936854 59
1796936859 54
1796936864 54
1796936869 54
1796936874 54
1796936879 54
1796936884 54
1796936889 54
1796936894 54
1796936899 54
1796936904 54
1796936909 54
1796936914 64
1796936919 64
1796936924 64
1796936929 64
1796936934 64
1796936939 64
```
</details>

---

