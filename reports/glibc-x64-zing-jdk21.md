---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-10 09:31:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 63 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 0 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 0 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 25-63 cores)</summary>

```
1796912772 63
1796912777 63
1796912782 58
1796912787 58
1796912792 58
1796912797 58
1796912802 58
1796912807 58
1796912812 58
1796912817 58
1796912822 58
1796912827 58
1796912832 58
1796912837 58
1796912842 58
1796912847 58
1796912852 42
1796912857 42
1796912862 42
1796912867 42
```
</details>

---

