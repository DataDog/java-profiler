---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-20 13:25:38 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 79 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 11 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 43-79 cores)</summary>

```
1797790853 79
1797790858 79
1797790863 79
1797790868 79
1797790873 79
1797790878 79
1797790883 77
1797790888 77
1797790893 77
1797790898 77
1797790903 60
1797790908 60
1797790913 60
1797790918 43
1797790923 43
1797790928 43
1797790933 43
1797790938 43
1797790943 43
1797790948 45
```
</details>

---

