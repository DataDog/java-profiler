---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 22:46:41 EST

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
| CPU Cores (start) | 25 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 10 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (2 unique values: 23-25 cores)</summary>

```
1797478883 25
1797478888 25
1797478893 25
1797478898 25
1797478903 25
1797478908 25
1797478913 23
1797478918 23
1797478923 23
1797478928 23
1797478933 23
1797478938 23
1797478943 23
1797478948 23
1797478953 23
1797478958 23
1797478963 23
1797478968 23
1797478973 23
1797478978 23
```
</details>

---

