---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 01:30:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 33 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 33-68 cores)</summary>

```
1797488798 33
1797488803 33
1797488808 42
1797488813 42
1797488818 42
1797488823 42
1797488828 42
1797488833 42
1797488838 42
1797488843 42
1797488848 42
1797488853 42
1797488858 42
1797488863 42
1797488868 42
1797488873 42
1797488878 42
1797488883 42
1797488888 42
1797488893 42
```
</details>

---

